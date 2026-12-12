# Interactive PCE shell

PCE now has two frontends over the same command engine. Running `pce` without
arguments in a terminal (or `pce shell`) opens an interactive shell. Existing
one-shot commands such as `pce vm stop 3 --yes` still execute once and exit.
A pipe/non-TTY never accidentally opens a prompt: use explicit one-shot commands
in scripts. `pce shell` requires terminal input and output.

## Build and install

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
sudo cmake --install build --prefix /usr/local
```

The editor is a small pinned BSD-licensed linenoise source copy, compiled into
pce. There is no readline/ncurses dependency, no package download during build,
and no remote service needed for the shell UI. Installation includes its license.
Standard C/C++ system libraries are still required. See
`third_party/linenoise/README.pce.md` for the source pin and local safety patches.
An ANSI-compatible UTF-8 terminal is recommended. This is a focused command
shell, not a full Cisco IOS emulator or an operating-system shell.

Logging provisioning is unchanged; existing settings remain valid. If needed:

```bash
sudo bash scripts/setup-logging.sh --user manage
```

## Sections and commands

```text
pce> enter vm
pce(vm)> help
pce(vm)> list
pce(vm)> info "Database Server"
pce(vm)> stop "Database Server"
stop VM #1 'Database Server'? [y/N] n
pce(vm)> exit
pce> enter vdi
pce(vdi)> list
pce(vdi)> info "Desk One"
pce(vdi)> enter template
pce(template)> list
pce(template)> info "Template One"
pce(template)> end
pce> quit
```

- `enter vm`, `enter vdi`, `enter template`, `enter setting`: navigate; no server query.
  Template retains the previous exit hierarchy: `exit` returns to VDI.
  VM, VDI and Setting return to root on `exit`.
- `exit`: one level up; at root it exits the shell.
- `end`: root section. `quit`: exit from any section.
- `list`: the current family's list. In VM mode this maps to `vms`; in VDI
  mode to `vdis`; in Template mode to `vdi template`.
- `info <id>`: object details. In VDI mode this is an alias for `vdi status <id>`.
- `status`: all VM statuses in VM mode; `status <id>` in VDI mode.
- Power verbs (`start`, `stop`, `pause`, `resume`, `reset`, `kill`) always require
  an explicit identifier. The section does **not** select a persistent target.
- Public commands work directly in every section: `cluster`, `version`, `whoami`,
  `logs status`, `config show`, help, history, cache status and navigation.
- `do <public-command>` is retained for compatibility, e.g. `do --debug version`.
  It does not bypass section restrictions, even inside the required section.
- `login <username>` / `logout` are available in every section. Logout removes
  the current OS user's local token; it does not claim to revoke a remote token.
- `cache status`: local snapshot count, accounting size and age. No server query.
- `history`: show numbered submitted commands, including errors, oldest first.
- `history clear`: clear in-memory command history and navigation draft.

### Categories and compatibility

| Category | Commands | Scope |
|---|---|---|
| Public / Help | `help [command]`, `?`, `<command> ?`, `commands` | Every section |
| Public / Session | `version`, `whoami`, `login <username>`, `logout` | Every section |
| Public / Inspection | `cluster`, `logs status`, `config show`, `cache status` | Every section |
| Public / History | `history`, `history clear` | Every section |
| Public / Navigation | `enter vm/vdi/template/setting`, `exit`, `end`, `quit` | Every section |
| VM | `list`, `refresh`, `status`, `info <id>`, power verbs | `enter vm` |
| VDI | `list`, `refresh`, `info <id>`, `status <id>` (compatibility alias), power verbs | `enter vdi` |
| Template | `list`, `refresh`, `info <id>`, power verbs | `enter template` |
| Setting | `logs enable`, `logs disable`, `logs level <info\|debug>`, `config set <key> <value>` | `enter setting`; mutations require root |

All three inventory sections retain the six existing power verbs: `start`,
`stop`, `pause`, `resume`, `reset`, `kill`, each requiring `<id>` and optionally
`--yes`/`-y`. An id is a row number, UUID or name; quote names containing spaces.

This intentionally changes **interactive** scope: at `pce>` a direct `vm stop 1`,
`vms`, `vm-info 1`, `vdi template`, `refresh vm` or `logs disable` is rejected with
an `enter <section>` hint before any backend call or settings write. The same
applies to a command for another family and to attempts through `do`/prefix
flags. Explicit canonical paths/VM aliases still work **inside their matching
section**, but local verbs are preferred. No bare-identifier shorthand is added
to the Shell.

The **one-shot CLI is unchanged**: `pce vms`, `pce vm stop 1 --yes`, `pce vm <name>`,
`pce vm-info 1`, `pce vdi template`, `pce logs disable` and `pce config set ...`
remain available for scripts without `enter`. `pce logs level debug` is a new
convenience spelling for `pce config set logging.level debug`.

Public means section-independent, not unauthenticated or privileged. Cluster
still reads the backend; status/config/history operations do not acquire root
permissions by entering a section. Completion snapshots remain VM/VDI/Template
only; Setting does not get an inventory, `list`, or `refresh` handler.

## Help, incomplete input and spelling suggestions

```text
pce(vm)> help stop
pce(vm)> stop ?
pce(vm)> ?
pce(vm)> sta
Ambiguous command. Candidates: start status. Nothing executed; ...
pce(vm)> stpo 3
Unknown command. Candidates: stop. Nothing executed; ...
pce(vm)> stop
Usage: vm stop <number|uuid|name> [--yes]
```

At root, `help` and `?` list Public commands and navigation. Inside VM, VDI,
Template or Setting, a standalone `?` lists **only that section's commands**;
`help` (also `--help`/`-h`) shows that section first and Public commands separately.
This is a display distinction, not an execution restriction: Public commands
still work everywhere. `<command> ?` keeps its targeted help behavior, including
Public or cross-section commands. `do ?` requests the Public/root overview. `commands` lists all five
categories. `help logs level` or `logs level ?` is allowed from any section and
never changes configuration. `help config set` includes supported keys/ranges.
Tab offers only available commands for execution; after `help`, cross-section
canonical command paths are also discoverable. Help and `?` are submitted with Enter. A quoted/escaped `?` in a target position
is literal data, not a help request. Suggestions are local, bounded comparisons
against keywords, not against remote inventories or arbitrary target values.
No abbreviation or spelling correction is executed automatically. Tab is the
explicit way to complete a prefix. Unknown identifiers are handled by the
existing target resolver, not silently changed to another VM.

## Tab completion and inventory snapshots

Tab completes the token at the **end of the line**; use End/Ctrl-E before Tab
if editing in the middle. A unique candidate is committed immediately to the
edit buffer (not a preview that cycles back to the original text). With multiple
candidates only their common prefix is committed. The next Tab uses that new
buffer and advances to the next argument. Repeated Tab on unchanged input does
not print the same menu repeatedly; editing the text/cursor resets that suppression.
Tab itself never runs a command.

For a syntactically complete command the shell displays
`Command complete. Press Enter to execute.` This is **not** a server-side check
of the target or permission. Optional flags can still be displayed, but Tab on
`stop 1 ` never implicitly appends `--yes`; type a flag prefix explicitly to
complete it. Invalid keywords/options and known configuration keys/enum values
receive context-specific, ranked spelling suggestions, including adjacent-letter
transpositions. Target names are never fuzzy-corrected. Quotes and escapes are inserted for names containing spaces, quotes
or backslashes. History and normal UTF-8 cursor editing are handled by the editor.

Tab uses only the command catalog and already-loaded local names. It never calls
sbell, reparses XML or makes a filesystem/network inventory query. Cold completion
shows a hint to run `list` or `refresh`; manually typed names/UUIDs still work.

```text
pce(vm)> refresh
Completion inventory refreshed.
pce(vm)> info Data<Tab>
# Proposes: info "Database Server"
```

`refresh` is an explicit read request for the current family, without printing a
table. Enter the appropriate inventory section first; there is no root/Setting
refresh operation.

Successful ordinary queries that already parse inventory feed their name/UUID
pairs to an optional observer. There is no extra query or second parse for
completion. VM and VDI/Template data have independent snapshots; successful
empty results replace old names with an empty snapshot. An optional failed
family query may leave the last successful snapshot for that separate family;
`cache status` exposes age. Snapshots are advisory, never proof of existence.

Duplicate/case-colliding names are suggested as UUIDs instead of selecting an
arbitrary machine. Names that resemble row numbers/UUID prefixes/options also
use UUID insertion. Unsafe control characters and oversized names are not put
into completion. Manually typed input still follows the existing resolver rules.

**Enter always uses the normal execution path.** An action still fetches current
inventory, resolves the target and asks for confirmation unless `--yes` was
explicitly supplied for that command. Stale completion never bypasses that path.
No sticky global `--yes`, implicit selected machine or cached VM status is added.
As before, UUIDs are the stable way to identify a target; row numbers can change
between successive inventories. Power actions are not parallelized or retried.

## Resource budgets and authentication

- No idle polling, inventory timer, worker thread, daemon or plugin subsystem.
  The prompt blocks waiting for terminal input. Help/navigation/Tab are local.
- At most **4096 entries and 512 KiB of accounted item/string storage per family**
  (VM, Desktop, Template), at most 20 displayed completion candidates. Vector,
  allocator and temporary duplicate-counting overhead are additional; this is
  not a bound on total process RSS. New snapshots replace, never append forever.
- No XML, disks, NICs or full VM records retained by the completion cache. Normal
  backend processing still has its existing XML/record memory requirements.
- Input is limited to 4096 bytes and 64 arguments. Oversized edited/pasted lines
  are rejected as a whole, not executed after truncation.
- History retains the last 200 submitted lines (at most 4096 bytes each), in
  memory only, plus one editing draft. No history file is created. Syntax errors,
  unknown commands, help, invalid options, backend failures and consecutive
  duplicates are retained, regardless of execution success. Password/confirmation
  prompts, recognized login/logout commands, blank lines, cancelled drafts,
  unsafe UTF-8/control characters and overflowed input are excluded. Arbitrary
  secrets pasted into an ordinary command cannot reliably be identified; use
  `history clear` if needed.
- Login attempts/logout and authentication failures invalidate suggestions.
  Login/logout also clear history. Token file metadata is checked at prompt
  boundaries; an external token replacement invalidates suggestions/history and
  revalidates the session at the next boundary. There is deliberately no file
  watcher or check on each Tab.
- Every backend command loads the current token from disk. The suggestion cache
  neither stores tokens nor supplies credentials for execution.

### Automatic authentication

At shell startup a present, non-empty token is validated with one read-only
`sbell user whoami` request, without printing its XML. No inventory is fetched.
A missing/empty/unloadable token, or an explicit Unauthorized response, enters:

```text
Login required. Ctrl-C or Ctrl-D cancels and exits the shell.
Username: operator
Password:
Login successful
pce>
```

Password echo is disabled. Credentials and automatic login entries are not
added to command history or log payloads. Failed login attempts allow a new
manual attempt; there is no timed or background retry loop. Login must save the
new token successfully before the shell resumes. If the token path cannot be
cleared/written (for example, a permissions problem), repair that local error;
the shell must not proceed with a stale token.

An Unauthorized response during a command immediately invalidates the local
session, clears history and completion, resets navigation to root and enters
the same login flow. `logout` also returns to that flow. **The failed command is
never replayed after login**, even if it was a power action. A mutation already
sent to the server may have an unknown outcome; verify state before trying again.
External token changes are checked at prompt boundaries; if the file disappears
while a backend command is being submitted, the token-load failure also enters
login. Expiry on the server while the shell is idle is detected on the next
backend response, not by polling or Tab.

Network/process failures or an unsuccessful response without an explicit auth
rejection are not proof of an invalid token. Startup/revalidation failure of that
kind exits with a diagnostic and retains the token, allowing a later manual
retry. Ordinary backend failures during an established session return to the
prompt without forcing logout. These changes are interactive-only: one-shot
commands still report authentication errors and exit, without prompting for a
username automatically.

The existing sbell interface passes authentication parameters/token through its
process arguments; this shell does not change that protocol. Avoid exposing
process listings to untrusted local users. The cache/history/log exclusions are
not a claim of secret-memory erasure or a replacement for host security.

## Keyboard, paste and failures

- Up/Down: history; Left/Right/Home/End and common Ctrl editing keys.
- Ctrl-C at a prompt: discard the line, keep the shell.
- Ctrl-C at password/confirmation: cancel the prompt and restore terminal echo.
  At an automatic login prompt, Ctrl-C or empty Ctrl-D exits the shell rather
  than providing an unauthenticated command prompt.
- Ctrl-C during sbell: cancel/reap active query children, report the result and
  return to the prompt (during initial validation/login it exits instead). A
  remote power request already sent may still have taken effect; the final
  state can be unknown.
- Ctrl-D on an empty edit line: exit the shell. Ordinary command failures and
  expired sessions enter automatic login rather than terminating the shell.
- SIGTERM/SIGHUP: restore terminal state and exit; backend child cleanup handles
  these signals as well. SIGKILL cannot be handled by any cleanup mechanism.
- Terminal resize is handled on SIGWINCH; no periodic resize polling.
- Bracketed multi-line paste is rejected as one command, not executed as a batch.
  This relies on the terminal honoring bracketed-paste mode; legacy terminals
  that send pasted carriage returns as Enter keys cannot distinguish them from
  actual keystrokes. Do not paste untrusted command text.
- No pipes, redirection, command substitution, variable expansion, `!` escape,
  batch language or OS command execution. Shell operators must be quoted if
  they are literal characters in a name. Literal `$...` is not expanded.

## Logs and settings during a session

Every shell session gets a `session_id`; each submitted command gets a distinct
`run_id`. Command elapsed time starts after submission and excludes time spent
at the prompt. `shell.started` / `shell.finished` are session lifecycle events,
not one very long VM command. Raw input and keystrokes/Tab attempts are not logged.

Configuration is read at command boundaries. Enter Setting before mutating it:

```text
pce> enter setting
pce(setting)> logs level debug
pce(setting)> logs status
pce(setting)> config set logging.archives 5
pce(setting)> logs level info
pce(setting)> exit
pce> config show
```

`logs level` accepts only `info` (INFO/WARN/ERROR) and `debug` (also DEBUG). It
changes the persistent `logging.level` key without enabling a disabled logger.
Setting changes require root in production; entering the section does not grant
privileges. `logs disable`, `logs enable`, level and other shared changes take
effect for the next command; no watcher is needed. Invalid levels/arguments leave
the existing configuration intact. Directory changes do not move/delete old logs.
Prefix flags on the startup command (`pce --debug shell`, `pce --no-log`) become
session defaults; prefix flags on an individual command affect only that command.
A session launched with `--no-log` remains explicitly opted out even if shared
logging is enabled. Default inventory concurrency is still 3, overridable with
`--query-concurrency 1..6` per session or command.

## Code layout and extension

| Component | Responsibility |
|---|---|
| `Error` | Central diagnostic text/builders and explicit display methods; see `errors.md` |
| `CommandCatalog` | Fixed command metadata used by help, validation, completion and safe log labels |
| `InputParser` | Bounded tokenization, quotes/escapes, no OS-shell interpretation |
| `CommandEngine` | One command transaction: settings, logging, validation, authentication, dispatch |
| `InteractiveShell` | REPL, section changes, session identity, submission/auth boundaries |
| `CommandHistory` | Session history storage, admission policy, display and navigation |
| `LineEditor` | The only linenoise adapter; terminal, signal and secret-prompt lifecycle |
| `CompletionCache` | Bounded name/UUID snapshots and local suggestions |
| `InventorySink` | Optional observer of already-parsed records; absent in one-shot mode |
| Existing commands/services | Actual VM/VDI/backend work, shared by both frontends |

To add a command, implement its handler using the existing command/service
pattern and register its canonical path, category, help group, local spellings
and argument metadata in `CommandCatalog`. `Root` metadata denotes Public;
visibility is attached to the full command path, not the first word (`logs status`
is Public while `logs level` is Setting). For a new
root backend command, connect it to the existing dispatcher. Completion and
help should derive from that metadata rather than maintaining separate lists.
Section-only aliases are translations into canonical commands, not separate
implementations of backend logic. Keep cache updates at parsed-result boundaries;
never fetch data from a completion callback or parse a printed table.

## Verification

The automated suites include parser/catalog/cache unit tests and actual PTYs:
quotes/UTF-8, local Tab, no extra sbell calls, independent family snapshots,
duplicate names, limits, cold/empty inventories, help, history, Ctrl-C/D,
password non-echo, cancellation, authentication invalidation, log settings,
multiline/oversized/NUL paste, idle behavior and terminal restoration.
Existing logging, concurrency and parser suites also run. Both Release and an
AddressSanitizer/UndefinedBehaviorSanitizer build were exercised in development.
These tests use a fake sbell; production backend/terminal compatibility still
requires a rollout test on the target Linux environment.

### Placement of Tab messages

When Tab prints a readiness/validation notice or a candidate menu, the current
prompt and input remain above it. The same input is redrawn below for editing:

```text
pce(vm)> cluster
Command complete. Press Enter to execute.
pce(vm)> cluster
```

The upper line is only a visual copy: it is not executed or added to history.
Repeated Tab on unchanged input still suppresses duplicate messages. Wrapped
input uses the editor's rendered character width, not its UTF-8 byte length.

### Session history

`history` is available directly at root and in VM/VDI/Template/Setting sections. It
includes its own submitted line. `history clear` removes all entries, including
itself; invalid history subcommands do not clear anything. Numbering is 1..N
within the retained list, not a persistent audit identifier.

Up/Down read the same `CommandHistory` entries that `history` displays; there is
no second list inside the editor. Up starts at the newest entry. Down past the
newest entry restores the draft you were typing before navigation. Editing a
recalled command does not overwrite the original entry; pressing Enter submits
and records the edited text as a new entry. Ctrl-C discards the draft. Recall
never executes a command; Enter still goes through normal parsing, validation,
fresh target resolution and confirmation. Commands are stored literally, not
rewritten to canonical forms: a relative command recalled in a different section
is interpreted in the current section, so review it before pressing Enter.

Implementation: `include/pvm/shell/CommandHistory.hpp` and
`src/shell/CommandHistory.cpp`. The module does not depend on linenoise, backend
calls, files or execution results. `InteractiveShell` owns its lifetime and
clears it at authentication boundaries. `LineEditor` only adapts the optional
linenoise navigation callback; passwords and confirmation prompts never enter
that path. No database, persistence interface, replay engine or background work
is introduced. Unit tests cover policy, bounds and navigation; PTY tests cover
failed submissions, recall/correction, drafts, clear, authentication and unsafe
paste round trips.

Unicode rows in `history` use a display-only left-to-right paragraph mark (LRM)
and a left-to-right isolate around the command (LRI/PDI). This keeps Persian-first
rows and their numbers left-aligned in bidi-aware terminals while preserving the
natural order of Persian letters. ASCII rows are unchanged. The marks never enter
the stored history, Up/Down recall, or executed input. Terminals without Unicode
bidi support retain their own rendering behavior; copying rendered history may
include the invisible display marks, so use Up/Down to recall the exact command.
