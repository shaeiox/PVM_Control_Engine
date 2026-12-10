#!/usr/bin/env bash
# Provision shared PCE logging. Does not install pce, run sbell, or touch tokens.
set -Eeuo pipefail
umask 077

usage() {
    cat <<'HELP'
Usage: sudo bash scripts/setup-logging.sh [--user manage] [--group pce-log] [--directory /var/log/pce]
Creates a dedicated shared log directory and /etc/pce/config if missing.
Existing configuration and logs are preserved. Run again safely to repair permissions.
The user must already exist. Log out/in after group membership changes.
Use an absolute, dedicated directory on a local filesystem, without symlinks.
HELP
}
die() { printf 'Error: %s\n' "$*" >&2; exit 1; }
user=manage
group=pce-log
directory=/var/log/pce
while (($#)); do
    case "$1" in
        --help|-h) usage; exit 0 ;;
        --user|--group|--directory)
            (($# >= 2)) || die "Missing value for $1"
            case "$1" in
                --user) user=$2 ;;
                --group) group=$2 ;;
                --directory) directory=$2 ;;
            esac
            shift 2 ;;
        *) die "Unknown argument: $1" ;;
    esac
done
((EUID == 0)) || die 'Run setup as root (sudo). Normal pce commands do not require root.'
[[ $user =~ ^[a-zA-Z_][a-zA-Z0-9_-]*\$?$ ]] || die 'Invalid user name'
[[ $group =~ ^[a-zA-Z_][a-zA-Z0-9_-]*\$?$ ]] || die 'Invalid group name'
for tool in getent id groupadd usermod install stat flock mktemp mv chmod chown; do
    command -v "$tool" >/dev/null || die "Required Linux command not found: $tool"
done
id "$user" >/dev/null 2>&1 || die "User '$user' does not exist; create it first or use --user."
[[ $directory == /* && $directory != *[[:cntrl:]]* ]] || die 'Directory must be absolute without control characters'
[[ $directory != */../* && $directory != */./* && $directory != */.. && $directory != */. && $directory != *//* ]] || die 'Use a normalized path without . or ..'
directory=${directory%/}
case "$directory" in
    ''|/var|/var/log|/etc|/etc/pce|/home|/root|/tmp|/usr|/opt|/run|/dev|/proc|/sys)
        die 'Choose a dedicated log subdirectory, not a system directory' ;;
esac
# Reject symlinks before privileged install/chown. Parent directories must be
# root-owned and not group/world writable, protecting pathname operations.
check_parents() {
    local path=$1 component current='' mode
    local -a parts
    IFS=/ read -r -a parts <<< "$path"
    for component in "${parts[@]}"; do
        [[ -n $component ]] || continue
        current+="/$component"
        [[ ! -L $current ]] || die "Symlink is not allowed: $current"
        if [[ -e $current ]]; then
            [[ -d $current ]] || die "Not a directory: $current"
            if [[ $current != "$path" ]]; then
                [[ $(stat -c %u -- "$current") == 0 ]] || die "Parent must be root-owned: $current"
                mode=$(stat -c %a -- "$current")
                (( (8#$mode & 0022) == 0 )) || die "Parent is group/world writable: $current"
            fi
        fi
    done
}
check_parents "$directory"
check_parents /etc/pce
if [[ -d /etc/pce ]]; then
    [[ $(stat -c %u /etc/pce) == 0 ]] || die '/etc/pce must be root-owned'
    mode=$(stat -c %a /etc/pce)
    (( (8#$mode & 0022) == 0 )) || die '/etc/pce must not be group/world writable'
fi
getent group "$group" >/dev/null || groupadd --system "$group"
if [[ $user != root ]]; then usermod -a -G "$group" "$user"; fi
install -d -o root -g "$group" -m 2770 -- "$directory"
install -d -o root -g root -m 0755 /etc/pce

safe_regular() {
    [[ ! -L $1 ]] || die "Refusing symlink: $1"
    if [[ -e $1 ]]; then
        [[ -f $1 && $(stat -c %h -- "$1") == 1 ]] || die "Expected regular, single-link file: $1"
    fi
}
# Configuration uses a different, root-only lock from log rotation.
safe_regular /etc/pce/.config.lock
exec {config_lock}>>/etc/pce/.config.lock
chmod 0600 /etc/pce/.config.lock
chown root:root /etc/pce/.config.lock
flock -w 5 "$config_lock" || die 'Configuration is busy; retry'
safe_regular /etc/pce/config
if [[ ! -e /etc/pce/config ]]; then
    temp=$(mktemp /etc/pce/.config.setup.XXXXXX)
    trap '[[ -z ${temp:-} ]] || rm -f -- "$temp"' EXIT
    printf 'logging.enabled=true\nlogging.directory=%s\nlogging.level=info\nlogging.max_bytes=10485760\nlogging.archives=5\n' "$directory" >"$temp"
    chown root:root "$temp"
    chmod 0644 "$temp"
    mv -T -- "$temp" /etc/pce/config
    temp=''
else
    [[ $(stat -c %u /etc/pce/config) == 0 ]] || die '/etc/pce/config must be root-owned'
    mode=$(stat -c %a /etc/pce/config)
    (( (8#$mode & 0022) == 0 )) || die '/etc/pce/config must not be group/world writable'
    printf 'Existing /etc/pce/config preserved (including enabled/disabled state).\n'
fi
flock -u "$config_lock"

# Do not replace or delete the rotation lock inode. Prefer running setup while
# pce is idle; the flock coordinates permission repair with normal writers.
safe_regular "$directory/.pce.lock"
exec {log_lock}>>"$directory/.pce.lock"
flock -w 5 "$log_lock" || die 'Logs are busy; retry'
for file in "$directory/.pce.lock" "$directory/pce.log"; do
    safe_regular "$file"
    if [[ -e $file ]]; then
        chown root:"$group" "$file"
        chmod 0660 "$file"
    fi
done
for ((i=1; i<=20; i++)); do
    file="$directory/pce.log.$i"
    safe_regular "$file"
    if [[ -e $file ]]; then
        chown root:"$group" "$file"
        chmod 0660 "$file"
    fi
done
flock -u "$log_lock"
printf '\nLogging directory prepared: %s\n' "$directory"
printf 'Shared config: /etc/pce/config\nGroup: %s; user: %s\n' "$group" "$user"
printf 'Log out/in (or start a new login session) to apply group membership.\n'
printf 'Check: pce logs status\nEnable/disable: sudo pce logs enable | sudo pce logs disable\n'
printf 'If configuration already existed, use sudo pce config set logging.directory "%s" to select this directory.\n' "$directory"
