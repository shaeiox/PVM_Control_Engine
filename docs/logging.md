# PCE Linux logging

PCE writes bounded, structured JSON Lines to `/var/log/pce/pce.log`. Shared
configuration lives in `/etc/pce/config`. No third-party C++ logging dependency,
background thread, daemon, or network log exporter is required.

## Build and provision

Requirements: Linux, a C++17 compiler and CMake 3.16+. Python 3 is optional for
the offline test suite. Provisioning uses Bash, coreutils, util-linux (`flock`),
and account-management tools (`getent`, `groupadd`, `usermod`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
sudo install -m 0755 build/pce /usr/local/bin/pce
sudo bash scripts/setup-logging.sh --user manage
```

`manage` must already exist. The script does **not** create a login account,
install the binary, call sbell, alter VM state, or touch authentication tokens.
Log out/in after group membership changes. Use a normal `manage` login for
routine VM operations; do not run the CLI as root merely to obtain log access.
Root and manage still use their own existing `$HOME/.config/pce/token` files.

Provisioned permissions:

| Object | Owner/group | Mode |
|---|---|---|
| `/etc/pce` | root:root | 0755 |
| `/etc/pce/config` | root:root | 0644 |
| `/etc/pce/.config.lock` | root:root | 0600 |
| `/var/log/pce` | root:pce-log | 2770 |
| `.pce.lock`, `pce.log`, archives | creator:pce-log | 0660 |

The directory's setgid bit preserves the group. File permissions are explicitly
set, independent of umask. Existing root-owned files remain usable by manage;
root can also append to files created by manage. The setup script preserves an
existing configuration (including a disabled setting) and logs. It repairs
permissions of known log filenames under the rotation lock. Run provisioning
while CLI activity is low. The log group is a **trusted operator group**: its
members can alter/delete these files. This is diagnostic history, not tamper-proof
audit storage. Do not add unrelated users to it.

## Commands

```bash
pce config show
pce logs status

# Shared persistent setting: root only, affects future invocations.
sudo pce logs disable
sudo pce logs enable
sudo pce logs level debug
sudo pce logs level info
# Equivalent configuration keys:
sudo pce config set logging.enabled false
sudo pce config set logging.level debug

# One invocation only; available to manage as well as root.
pce --no-log vm status
pce --debug vm stop 3 --yes
```

Global options are **prefix options**, before the command. `--debug` does not
override a disabled logger. `--no-log` never updates shared configuration and
creates/opens no log files. Commands already in flight keep their original
settings. The disable command itself can log its start, configuration change,
and completion under the old enabled setting. Enabling from disabled takes
effect on the next invocation. Disabling does not delete existing files.
`logs status` explicitly probes the directory with a temporary file, even while
logging is disabled; this checks readiness, not event logging.

### Change directory

Use a dedicated directory on a **local** filesystem. Provision the same group
permissions before selecting it; a root-only write probe cannot prove that the
manage account will have access.

```bash
sudo bash scripts/setup-logging.sh --user manage --directory /var/log/pce-custom
sudo pce config set logging.directory /var/log/pce-custom
# Run this as manage, in a fresh login session:
pce logs status
```

The script rejects symlinks and unsafe parent directories. The CLI also rejects
relative paths, dot components, control characters, symlink components, and
world-accessible log directories. It does not create privileged directories or
escalate permissions. Configuration changes are root-only, validated, serialized
by a separate lock, and saved by atomic rename with configuration fsync.
There is no environment variable or production CLI flag for substituting an
untrusted configuration file. Invalid configuration disables logging with one
warning for ordinary commands; `config show` / `logs status` report failure.
A missing config uses the defaults below; a missing log directory is **not**
silently replaced with a user-home directory.

Changing the directory does not move or delete old logs. The old directory keeps
consuming space until an operator archives/removes its files. Budgeting only
applies to the currently selected directory.

## Disk budget and rotation

Defaults:

```text
logging.enabled=true
logging.directory=/var/log/pce
logging.level=info
logging.max_bytes=10485760
logging.archives=5
```

This keeps **one active file plus five archives, each at most 10 MiB**, for at
most 60 MiB of managed record content in the active destination. Lock files,
filesystem metadata/allocation, unrelated files and former destinations are not
included. There is no unbounded time-based retention or raw XML dump mode.

```bash
sudo pce config set logging.max_bytes 5242880
sudo pce config set logging.archives 3
sudo pce config set logging.level info
```

Limits: 16 KiB–1 GiB per file; 0–20 archives. Zero archives discards the previous
active file at rotation. New settings apply on the next invocation/write.
Old archives exceeding a reduced count/size are removed then. A process already
running with old limits may still write according to them; quiesce existing
commands before relying on a newly lowered cap. A disabled logger does not
perform background cleanup. Full records are bounded to 8 KiB; text fields and
oversized field sets are visibly truncated, preserving valid single-line JSON.

Each record is appended under a shared `flock`. Every writer verifies that its
open file still matches the active pathname after another writer rotates it;
old descriptors are reopened. The lock inode is never rotated. Do **not** delete
`.pce.lock` while PCE is running, and do **not** configure logrotate to rotate the
same files. Only one component should own rotation. Startup prunes obsolete
archives under the same lock. Interrupted partial final records are removed
before appending the next complete record.

Lock acquisition waits at most 50 ms. If contention lasts longer, logging for
that invocation is disabled with one stderr warning; the VM command continues.
Permission failures, unavailable storage, or write errors also disable further
logging for that invocation, without retry storms or an in-memory queue. No
logger can guarantee available storage against other applications filling the
disk; use quotas or a dedicated filesystem for a host-wide hard limit.

## Recorded events

Every event has UTC RFC3339 timestamps with milliseconds, `run_id`, PID, real
and effective Linux UIDs, level, event name, and span identifiers. Durations use
`steady_clock`, independent of wall-clock/NTP adjustments. `command.started`
includes the canonical allowlisted command/action and CLI version. UIDs identify
the OS actor (including real/effective distinction); they are not the remote
sbell account. Logging does not make extra whoami/network calls to identify it.

`INFO` includes:

- Command start/finish, exit code, result and end-to-end elapsed time.
- Each sbell request and child-process start/finish, exit status/signal, response
  byte count, and duration; process success and response success are separate.
- Login attempt duration (no credentials), power action, stable target UUID,
  family, confirmation mode, user cancellation, and request result.
- Interactive confirmation time, measured separately from the backend request.
- Optional family-query failures are visible warnings even when the command
  succeeds with partial data.

`DEBUG` additionally includes token file load/save timings (no token/path),
inventory fetching, parser duration/record counts, family aggregation, global
UUID target resolution and table/detail formatting. Small XML field accessors
are deliberately not individually logged. The current XML parser is a permissive
string extractor, not a full validating XML parser; a parse span finishing does
not certify schema validity.

A request duration is **client-observed**: process setup, sbell's own work and
output collection. It is not pure server/network time. Nested span durations
are inclusive; do not sum parent and child durations as independent costs.
Concurrent inventory requests also overlap: even the sum of sibling request
durations can exceed wall time. Use `inventory.query_batch.finished.duration_ms`
for batch wall time and `command.finished.duration_ms` for the whole command.
`inventory.query_batch` records query count and the concurrency limit. Requests
include `family_type` at INFO; parse events carry it at DEBUG. Explicit detached
span parents preserve the tree when requests finish out of order.
The existing Process runner combines stdout/stderr, so `response_bytes` counts
both streams, not XML bytes alone. No retry or sbell timeout has been added. Inventory queries now use bounded concurrency; see `query-concurrency.md`.
A missing finish event after a crash or forced kill means the outcome is unknown,
not that the VM action necessarily failed.

### Correct success semantics

Required backend error responses now propagate a nonzero CLI exit status rather
than printing an error payload and exiting zero. An optional unsupported family
can still be skipped. Cancellation has outcome `cancelled`, not technical failure.
A successful power response is recorded as `request_succeeded` with
`state_verified=false`. The CLI prints “request succeeded (VM state not verified)”
instead of claiming that the VM has already stopped/started. No post-action polling
or retry is performed, and a process/request failure does not establish the final
VM state.

### Security and outputs

Logs do not receive raw argv, passwords, tokens, full XML, VM names, or exception
messages. Only selected metadata is passed to the logger. Text is escaped to
single-line ASCII JSON; non-ASCII bytes are escaped individually. The log sink
rejects symlinks, multiple hard links, nonregular files and mismatched file groups.
The ordinary CLI may still display existing backend diagnostics on stderr; if
an operator captures terminal output elsewhere, that capture is not this redacted
log stream. Logging never writes records to stdout, preserving normal pipe output.

No per-record fsync is used. Records are written synchronously to the OS, but
recent records can be lost after power failure. This avoids forcing a physical
disk commit for every event. There is no background logger thread; child processes use posix_spawnp and a single-threaded poll loop.
Local I/O itself can still block on a broken/slow filesystem; the lock timeout
is not a general disk-I/O timeout. Use local healthy storage, not NFS/FUSE.

## Read and troubleshoot

```bash
tail -f /var/log/pce/pce.log
jq 'select(.event == "command.finished")' /var/log/pce/pce.log
jq 'select(.event == "inventory.parse.finished") | {run_id,duration_ms,record_count}' /var/log/pce/pce.log
jq 'select(.run_id == "PASTE_RUN_ID_HERE")' /var/log/pce/pce.log
pce logs status
id manage
ls -ld /var/log/pce
```

`logs status` reports configured limits, currently managed file bytes, directory
writability and whether the current invocation's sink is active. Sizes are a
best-effort snapshot while other processes may write. One generic warning per
invocation indicates the logger failed open; do not assume a complete history
if that warning occurred.

## Verification and overhead

```bash
ctest --test-dir build --output-on-failure
python3 tests/LoggingBenchmark.py build/logging-test-driver
# Optional, as a normal user with noninteractive sudo; temporary files only:
python3 tests/LoggingPrivileges.py build/logging-test-driver
shellcheck scripts/setup-logging.sh
```

Integration tests use a fake sbell and isolated HOME/config/log directories. They
cover failures/cancellation, timings, redaction, disabled modes, path changes,
rotation, concurrent writers, bounded records, partial writes, unsafe links,
configuration validation and unavailable logging. The optional privilege test
checks root/non-root sharing, rotation and root-only settings without installing
users/groups or writing `/etc/pce`.

The benchmark interleaves 100 measured `version` runs per mode after warmup,
including process startup. A local Release-build sample on the development
sandbox had medians **1.753 ms disabled / 1.882 ms INFO / 1.883 ms DEBUG**. These
are small-command observations, not a guarantee for your server or real VM
workloads. DEBUG on `version` does not exercise parser instrumentation. Measure
representative inventories and real sbell workloads on the target host as well.


## Interactive shell

See `interactive-shell.md`. Shell commands use the same engine and safety rules.
A `session_id` groups the session; every command gets a new `run_id`. Prompt idle
time is not included in command durations. Shared settings are reloaded at the
next command boundary, so enable/disable/path changes do not require exiting
the shell. Keystrokes, completion attempts and raw input are never event payloads.

### Categorized Shell settings

In the interactive Shell, `logs status` and `config show` are Public commands
available in every section. Mutations require `enter setting` first:

```text
pce> enter setting
pce(setting)> logs level debug
pce(setting)> logs status
pce(setting)> logs level info
```

`logs level <info|debug>` uses the existing `LogSettings::set("logging.level", ...)`
path, including root checks, validation and atomic persistence; it is not a second
configuration mechanism. `info` includes INFO/WARN/ERROR; `debug` additionally
includes DEBUG. Changing the level does not enable disabled logging. Subsequent
commands/invocations reload it; `--debug` and `--no-log` keep their temporary
session/command override behavior. Root/other-section attempts (including `do`)
are rejected before a settings write. This Shell scope rule does not restrict
existing non-interactive CLI commands or scripts.
