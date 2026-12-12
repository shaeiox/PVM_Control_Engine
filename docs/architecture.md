# PCE — PVM Control Engine

## Architecture and Execution Handbook

| | |
|---|---|
| **Product** | `pce` — PVM Control Engine (command-line control plane for the sbell / PVM platform) |
| **Version described** | 1.0.0 (`VersionCommand::VERSION`) |
| **Language / standard** | C++17, no third-party runtime dependencies |
| **Platform** | Linux (POSIX process control, `termios`, `flock`, `posix_spawnp`) |
| **Document type** | Architecture reference + execution walkthrough |
| **Audience** | Operators, integrators, and maintainers who must understand or extend PCE **without reading the source first** |
| **Status** | Living document — see §20 “Keeping this document true” |

---

## Table of contents

1. [Purpose, audience and scope](#1-purpose-audience-and-scope)
2. [System overview](#2-system-overview)
3. [Quick start](#3-quick-start)
4. [Repository map](#4-repository-map)
5. [Startup and dispatch — the master schematic](#5-startup-and-dispatch--the-master-schematic)
6. [Command surface: catalog, sections, validation](#6-command-surface-catalog-sections-validation)
7. [Authentication and session lifecycle](#7-authentication-and-session-lifecycle)
8. [Backend access layer](#8-backend-access-layer)
9. [Target resolution and power actions](#9-target-resolution-and-power-actions)
10. [Output contracts](#10-output-contracts)
11. [Logging and configuration subsystem](#11-logging-and-configuration-subsystem)
12. [Interactive shell subsystem](#12-interactive-shell-subsystem)
13. [Error handling model](#13-error-handling-model)
14. [End-to-end walkthroughs](#14-end-to-end-walkthroughs)
15. [Security, reliability and resource budgets](#15-security-reliability-and-resource-budgets)
16. [Extension guide](#16-extension-guide)
17. [Operations runbook](#17-operations-runbook)
18. [Testing and verification](#18-testing-and-verification)
19. [Known limitations and non-goals](#19-known-limitations-and-non-goals)
20. [Keeping this document true](#20-keeping-this-document-true)
21. [Glossary](#21-glossary)
- [Appendix A — Exit codes](#appendix-a--exit-codes)
- [Appendix B — Log event catalog](#appendix-b--log-event-catalog)
- [Appendix C — Configuration keys and limits](#appendix-c--configuration-keys-and-limits)
- [Appendix D — Source index](#appendix-d--source-index)
- [Appendix E — Rendering this document to PDF](#appendix-e--rendering-this-document-to-pdf)

---

## 1. Purpose, audience and scope

This document explains **what PCE is, how a command travels from a keystroke
or an `argv` entry to a backend effect, and where every decision is made**.
It is written to be sufficient on its own: an engineer who has never opened
the repository should be able to predict the tool's behaviour — including
its failure modes — from this text.

**The central claim of the design:** PCE is deliberately *thin*. It is an
argument-parsing, safety-checking, formatting and auditing layer around one
external binary (`sbell`). It does not re-implement a hypervisor, a
scheduler, an inventory database or an authentication server. Everything
that changes real state happens in exactly one place: a single `sbell`
invocation. This constraint is what makes the whole system readable, and
this document is organised around it.

**In scope**

- Process entry, option parsing, and the two frontends (one-shot CLI,
  interactive shell).
- The command catalog: what commands exist, where they are legal, how they are
  validated.
- Authentication, token storage, session expiry, and re-authentication.
- Backend access: process spawning, bounded query concurrency,
  cancellation, XML acceptance.
- Target resolution (row number / UUID / name) and the power-action pipeline.
- Output formats, exit codes, logging, configuration, and error wording.
- Security posture, resource budgets, extension recipes, and an operator
  runbook.

**Out of scope** (documented as deliberate non-goals in §19)

- The internal behaviour, schema and performance of the sbell backend itself.
- Hypervisor, storage, network or desktop-session mechanics.
- Any GUI, REST API, daemon mode, plugin system or cross-platform port.

### 1.1 Conventions used in this document

| Convention | Meaning |
|---|---|
| `pce>` / `pce(vm)>` | Interactive prompt; the text in parentheses is the active section |
| **`sbell`** in monospace | The external backend CLI that PCE executes |
| Box diagrams | Data or control flow; drawn in `text` blocks so they survive PDF conversion |
| Tables | Normative contracts (exit codes, limits, field meanings) |
| “MUST / MUST NOT” | A constraint enforced in code today, not an aspiration |
| `§n` | Cross-reference to chapter *n* of this document |

---

## 2. System overview

### 2.1 What the tool is

PCE (`pce`) is a single Linux binary that gives operators a safe, scriptable
and auditable way to inspect and control **virtual machines**, **virtual
desktops (VDI)** and **desktop templates** on a PVM cluster. It talks to the
platform only through the vendor's `sbell` command-line client, passing the
operator's session token on each call.

Two frontends share one engine:

- **One-shot mode** — `pce vm stop 3 --yes`. Used by scripts, cron and CI.
  Reads arguments, executes once, exits with a meaningful status code.
- **Interactive shell** — `pce` on a TTY, or `pce shell`. A sectioned REPL
  (`public`, `vm`, `vdi`, `template`, `setting`) with Tab completion,
  history, in-session re-authentication and confirmations.

### 2.2 Context diagram

```text
                +---------------------------------+
                |      Operator / automation      |
                |      (terminal, script, CI)     |
                +---------------------------------+
            argv, stdin          |                stdout, stderr,
                                 v                exit code
                +---------------------------------+
                |       pce  (this project)       |
                |        C++17, one binary        |
                |         no runtime deps         |
                |       (editor is vendored)      |
                +----------------+----------------+
                                 |
         +-----------------------+---------------------+
         |                       |                     |
         v                       v                     v
 +-----------------+   +-------------------+ +-------------------+
 |      sbell      |   |   $HOME/.config   | |  /etc/pce/config  |
 |    (external)   |   |     pce/token     | |   /var/log/pce/   |
 |      binary     |   +-------------------+ |    *.log files    |
 +-------+---------+                         +-------------------+
         |
         v
 +-----------------+
 |   PVM backend   |
 |     (vendor)    |
 +-----------------+
```

PCE holds **no** state of its own between invocations other than the session
token file. Every inventory read hits the backend; every control action is a
single backend request. There is no cache that can go stale and cause an
action to be sent to the wrong object (§9.3).

### 2.3 External interfaces

| Interface | Direction | Contract |
|---|---|---|
| `sbell` binary on `PATH` | out | Spawned per request; receives module, operation, XML params, token as `argv` |
| Backend XML responses | in | Tag-only XML; success = `<status>success</status>` (§8.5) |
| `$HOME/.config/pce/token` | both | Session token, `0600`, directory `0700`, atomically replaced (§7.3) |
| `/etc/pce/config` | both | Shared logging configuration, root-owned, validated on read (§11.4) |
| `/var/log/pce/pce.log` | out | Structured JSON Lines, rotated in place, group-shared (§11.5) |
| Terminal (TTY) | both | Line editing, Tab completion, secret prompts (shell only) |
| Environment | in | `HOME` only (token location). No other variable alters behaviour. |

### 2.4 Technology decisions and their consequences

| Decision | Consequence |
|---|---|
| No third-party libraries | Build needs only a C++17 compiler and CMake 3.16+. The line editor is a pinned BSD-licensed linenoise source copy compiled in — no readline/ncurses, no download at build time. |
| `posix_spawnp` + `poll`, no threads | Concurrency is process-level and single-threaded in the parent; the logger's context stack never needs locking (§8.2). |
| Hand-written tag-only XML reader | Tiny and predictable, but *not* a general XML parser: attributes, namespaces and DTDs are rejected, not ignored (§8.6). |
| One shared engine for both frontends | A command behaves identically in scripts and in the shell, apart from scope rules (§6.3) and confirmation prompts. |
| All diagnostics in one file | Every user-facing message is auditable in `src/core/Error.cpp`; guards in CI forbid inline literals elsewhere (§13). |

---

## 3. Quick start

```bash
# Build and test
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

# Install the binary (docs and helper script are installed too)
sudo cmake --install build --prefix /usr/local

# One-time host provisioning, as root. Creates /etc/pce/config and
# /var/log/pce with the shared log group. Does not install pce, does not
# call sbell, does not touch tokens.
sudo bash scripts/setup-logging.sh --user manage

# First use, as the operator account (not root)
pce login <username>      # password prompt; token stored under your $HOME
pce vms                   # inventory table
pce vm stop 3             # asks for confirmation
pce vm stop 3 --yes       # unattended
pce                       # interactive shell (TTY required)
pce help                  # full command listing
```

Three rules that prevent most first-day confusion:

1. **Global options come before the command.** `pce --debug vms`, never
   `pce vms --debug`.
2. **`sbell` must be on `PATH`** and the account must already exist on the
   platform.
3. **Logging failures never block work.** If `/var/log/pce` is not
   provisioned, you get one warning per invocation and the command still
   runs (§11.2).

---

## 4. Repository map

```text
PVM_Control_Engine/
|-- CMakeLists.txt              one library (pvm_core) + pce + tests
|-- include/pvm/                public headers, mirroring src/
|   |-- cli/                    engine, catalog, one class per command
|   |-- shell/                  REPL, line editor, history, completion cache
|   |-- core/                   records, XML, formatting, errors, resolver
|   |-- sbell/                  backend client, process runner, queries
|   |-- auth/                   login + token store
|   |-- services/               shared power-action pipeline
|   `-- logging/                logger and configuration
|-- src/                        implementations (46 translation units)
|-- tests/                      6 C++ suites, 6 Python suites, fixtures,
|                               3 benchmarks
|-- third_party/linenoise/      pinned editor, BSD-2-Clause, local patches
|-- scripts/setup-logging.sh    privileged, idempotent host provisioning
`-- docs/                       this handbook + 5 focused topic notes
```

### 4.1 Module responsibilities

| Layer | Directory | Responsibility | Never does |
|---|---|---|---|
| **Entry** | `src/main.cpp`, `cli/Application.*` | Exception guard, option parsing, mode selection | Know any command |
| **Frontend** | `cli/CliApp`, `shell/InteractiveShell` | Argument dispatch (one-shot) / REPL loop (shell) | Format tables, touch the backend directly |
| **Engine** | `cli/CommandEngine.*` | One command transaction: logging, validation, auth, dispatch, exit code | Parse inventory, prompt for passwords |
| **Catalog** | `cli/CommandCatalog.*`, `cli/CommandAliases.*` | What exists, where it is legal, arity, help text, Tab candidates, spelling suggestions | Execute anything or call the backend |
| **Commands** | `cli/*Command.*` | One behaviour each: fetch → parse → resolve → format / act | Duplicate XML or process logic |
| **Services** | `services/*` | Cross-family logic: target resolution, confirmation, request, message | Read XML directly |
| **Domain** | `sbell/ObjectsQuery`, `sbell/VdiQuery` | Query construction, family policy, record flattening | Decide which object an id names |
| **Boundary** | `sbell/InventoryXml`, `core/Xml` | Accept/reject response structure; extract scalars | Print, log, or guess |
| **Transport** | `sbell/SbellClient`, `sbell/Process` | Spawn, drain, classify, bound concurrency, cancel | Interpret business meaning |
| **Auth** | `auth/Login`, `auth/TokenStore` | Credential exchange; token persistence | Decide when to re-authenticate |
| **Inspection** | `logging/Logger`, `logging/LogConfig` | Structured events; configuration validation and atomic writes | Receive payloads, tokens or names |
| **Presentation** | `core/Error`, `core/Format`, per-command `format()` | All wording, column layout, exit-code mapping | Print from inside builders |

The dependency direction is strictly downward in that table. A command may
use a service; a service may use a query; a query may use the client;
nothing in the lower layers knows about a command. This is what allows the
same engine to back both frontends, and it is the property to preserve when
extending (§16).

---

## 5. Startup and dispatch — the master schematic

This chapter is the requested end-to-end picture: **from process start to
the moment a request reaches the backend**. Each stage below names the
component that owns it so the diagram can be used as a navigation index into
the source.

### 5.1 Stage 0 — process entry

```text
   kernel execve("pce")
            |
            v
   +-----------------------------------------------------+
   | src/main.cpp :: main(argc, argv)                    |
   |   try { return pvm::runApplication(argc, argv); }   |
   |   catch (any std::exception) {                      |
   |       Error::showException(e);     --> stderr       |
   |       return 1;                                     |
   |   }                                                 |
   +------------------------+----------------------------+
                            |
                            v
   +-----------------------------------------------------+
   | cli/Application.cpp :: runApplication()             |
   |  (the only place that chooses a frontend)           |
   +-----------------------------------------------------+
```

`main()` intentionally contains no logic beyond the last-resort exception
guard. Any exception that escapes the engine still produces a single `Error:
<detail>` line on stderr and exit code `1` — never a stack trace and never a
zero exit status.

### 5.2 Stage 1 — global options and mode decision

```text
   original = argv[1..n]            (kept verbatim)
   args     = copy of original

   parseGlobalOptions(args, options)
     consumes ONLY leading tokens:
        --debug                 -> options.debug      = true
        --no-log                -> options.noLog      = true
        --query-concurrency N   -> 1..6 (one digit) -> options.concurrency
     stops at the first token that is not one of these.
     returns false if N is missing or outside 1..6.

        |
        +-- false --------------------------> executeCommand(original)
        |                                     (engine reports usage, exit 2)
        v
   requestedShell = (args == {"shell"})

   (requestedShell || args.empty()) ?
        |
        +-- no -----------------------------> executeCommand(original)
        |
        +-- yes --> both stdin and stdout are TTYs ?
                     |
                     +-- yes --------------> InteractiveShell::run(options)
                     |
                     +-- no, requestedShell -> executeCommand({"shell"}, ...,
                     |                         "requires terminal", exit 2)
                     |
                     +-- no, empty argv ----> executeCommand(original)
                                               -> usage, exit 2
```

Four consequences worth stating explicitly, because they are frequently
misunderstood:

1. **A pipe can never open a prompt.** With no arguments and a non-TTY stdin,
   `pce` prints usage and exits `2` instead of blocking on input. Automation
   that accidentally runs bare `pce` fails fast rather than hanging.
2. **`pce shell` with a non-TTY is an error, not a silent one-shot.** Exit `2`
   with `Interactive shell requires terminal input and output.`
3. **Options are positional.** They are consumed only from the front. A token
   after the command word reaches command validation instead.
4. **`--query-concurrency` accepts exactly one digit, 1–6.** `9`, `0`, `10`
   and `3x` all fail with the global-usage message and exit `2`.

### 5.3 Stage 2 — the command transaction (engine)

Everything that is not “open the shell” funnels through one function. It is
the accountability boundary of the product: exactly one transaction per
invocation, one log `run_id`, one exit code.

```text
 executeCommand(originalArgs, settings, defaults, local, outcome)
 |
 | 0. *outcome = {}                     (reset structured result)
 |    options = defaults; copy the prefix options again
 |    (so a session default can be overridden per command)
 |
 | 1. NORMALISE                         CommandCatalog::normalize()
 |    - apply aliases (vm-status -> vm status, vm-info -> vm info)
 |    - -h/--help/?  -> help     -V/--version -> version
 |    - shorthand: "vm X" in {info,status,<verb>}? -> "vm info X"
 |                 "vdi X"                        -> "vdi status X"
 |                 "vdi template X"               -> "vdi template info X"
 |    (skipped when exactCommand is set: the shell already resolved scope)
 |
 | 2. LOGGER INIT                       prepareLogger()
 |    load /etc/pce/config -> apply --no-log / --debug -> Logger::initialize
 |    config unreadable => logging off for this run + ONE stderr warning
 |    open log span "command" (INFO) with command label, version, concurrency
 |
 | 3. VALIDATE                          CommandCatalog::validate()
 |    arity, allowed flags, enum values, shell-only commands
 |    failure => Error::show(...) and exit 2, backend never contacted
 |
 | 4. ROUTE (first match wins)
 |    +--------------------------------------------------------------+
 |    | local callback (shell: navigation etc.) -> local()           |
 |    | help            -> HelpCommand / CommandCatalog::help        |
 |    | logs | config   -> LoggingCommand::run                       |
 |    | logout          -> clear inventory + TokenStore::clear       |
 |    | refresh         -> scope fetch, no table (interactive only)  |
 |    | shell           -> "already active", exit 2                  |
 |    | otherwise       -> CliApp::run(...)                          |
 |    +--------------------------------------------------------------+
 |
 | 5. CliApp::run  (one-shot dispatch)
 |    expand aliases again (idempotent) -> built-ins -> SbellCommands::exists?
 |    SbellCommands::create(name, client, args)
 |    NOTE: the token is loaded *here*, at the last responsible moment
 |
 | 6. COMMAND EXECUTES                 (see 8 and 9)
 |    inventory fetch -> parse -> resolve -> format  |  act
 |
 | 7. OUTCOME MAPPING (typed catch blocks, in this order)
 |    ProcessInterrupted -> 128 + signal   (outcome logged "cancelled")
 |    ActionCancelled    -> 1              ("cancelled")
 |    TokenUnavailable   -> 1              (shell: "Authentication required.")
 |    SessionExpired     -> 1              (shell: request re-login)
 |    BackendFailure     -> 1              (raw backend payload shown)
 |    std::exception     -> 1
 |    success            -> 0   or  command-specific 1 (e.g. logs status)
 |
 | 8. command.finish(outcome, exit_code); Logger::close()
 v
 exit code returned to main()
```

### 5.4 Stage 3 — how a command reaches the backend

```text
  Command object (e.g. ListVMsCommand)
        |
        | client passed in by CliApp; token already loaded
        v
  ObjectsQuery::fetch(client)  /  VdiQuery::fetchAllDesktops(client)
        |
        v
  SbellClient::queryObjects(types)   SbellClient::execute(module, op, params)
        |                                     |
        | one query document per type         | builds the argv vector
        v                                     v
  Process::runBatch(commands, limit)    Process::run(argv) = runBatch(..., 1)
        |                                     |
        | posix_spawnp / poll / read / waitpid|
        v                                     v
  classify(result)
     --- UnAuthorized markers -> throw SessionExpired
     --- exit code != 0       -> throw BackendFailure(processExitFailed)
     --- empty output         -> throw BackendFailure(emptyResponse)
     --- otherwise            -> return the raw payload
        |
        v
  InventoryXml::read(xml, objectTag)   <-- structural acceptance boundary
        |
        v
  parseVms / parseDesktops   ->  std::vector<VmRecord|DesktopRecord>
        |
        +--> InventorySink (shell completion snapshot), if attached
        |
        v
  IdentifierResolver (only for commands that name one object)
        |
        v
  formatter  ->  std::string returned to CliApp  ->  std::cout
```

The important structural point: **the token is loaded immediately before the
command is constructed, and never stored in the client for reuse across
commands.** A token removed or replaced on disk therefore takes effect on
the next command, which is precisely the behaviour the shell relies on
(§12.4).

### 5.5 Which stage owns which decision

| Decision | Owner | Chapter |
|---|---|---|
| Shell or one-shot? | `runApplication` | §5.2 |
| Are the options syntactically valid? | `parseGlobalOptions` | §5.2 |
| Is the command spelled correctly / does it exist here? | `CommandCatalog::validate` | §6.4 |
| Is logging on, and at what level? | `prepareLogger` + `LogConfig` | §11.2 |
| Which object does the id name? | `IdentifierResolver` / `ActionTargetResolver` | §9 |
| Is the response trustworthy enough to act on? | `InventoryXml` | §8.6 |
| Is this an authentication failure? | `SbellClient::classify` | §8.4 |
| Should the shell ask for a password? | `InteractiveShell` | §12.4 |
| What is the process exit code? | `executeCommand` catch blocks | §5.3, App. A |

### 5.6 Invocation modes at a glance

| Invocation | stdin/stdout | Result |
|---|---|---|
| `pce` | both TTYs | Interactive shell at `pce>` |
| `pce` | piped / redirected | Usage error, exit `2` (never a prompt) |
| `pce shell` | both TTYs | Interactive shell |
| `pce shell` | not TTYs | “requires terminal”, exit `2` |
| `pce <cmd> …` | anywhere | One-shot execution, exit code per App. A |
| `pce --debug <cmd>` | anywhere | One-shot with DEBUG logging for this run |
| `pce --no-log <cmd>` | anywhere | One-shot with logging off for this run |
| `pce --query-concurrency 1 <cmd>` | anywhere | One-shot, serial inventory reads |

---

## 6. Command surface: catalog, sections, validation

### 6.1 One table drives everything

`CommandCatalog` is a fixed, ordered table of 52 specifications — **not** a
plugin framework. Each row is a `CommandSpec`:

| Field | Meaning | Used by |
|---|---|---|
| `path` | Canonical token path, e.g. `{vm, stop}` | dispatch, help, validation, log labels |
| `section` | `Root` (= Public) / `Vm` / `Vdi` / `Template` / `Setting` | shell scope, help grouping |
| `group` | Display subgroup inside a section body | help rendering |
| `shellPaths` | Local spellings inside the section, incl. compatibility aliases | `inSection()` translation, Tab |
| `cliOnly` / `shellOnly` | Legal in exactly one frontend | validation |
| `arguments` | Rendered after the path in help and usage errors | help, `Error::commandUsage` |
| `minArgs` / `maxArgs` | Arity bound applied to the argument tail | validation |
| `target` + `targetKind` | Command names one object of a family | Tab completion from snapshots |
| `power` | Lifecycle verb; `--yes`/`-y` accepted | flag validation, confirmation |

Because help, validation, Tab completion, scope errors, spelling suggestions
and log labels all read this one table, **it is impossible for the
documentation and the parser to disagree about what exists.** Adding a
command is a table row plus a handler (§16).

Current composition (verified against `CommandCatalog::commands()`):

| Section | Specs | Examples |
|---|---|---|
| Public (`Root`) | 20 | `help`, `commands`, `version`, `whoami`, `login`, `logout`, `cluster`, `logs status`, `config show`, `cache status`, `history`, `history clear`, `enter *`, `exit`, `end`, `quit`, `shell` |
| VM | 10 | `vms`, `refresh vm`, `vm status`, `vm info`, six power verbs |
| VDI | 9 | `vdis`, `refresh vdi`, `vdi status`, six power verbs |
| Template | 9 | `vdi template`, `refresh template`, `vdi template info`, six power verbs |
| Setting | 4 | `logs enable/disable/level`, `config set` |
| **Total** | **52** | 18 power verbs, 21 commands with a resolvable target |

### 6.2 The two frontends deliberately differ in scope

| | One-shot CLI | Interactive shell |
|---|---|---|
| Command spelling | Canonical paths, VM/VDI shortcuts, bare-id shorthand | Section-local verbs (`list`, `info`, `stop <id>`) plus canonical paths |
| `enter`, `end`, `quit`, `cache`, `history`, `refresh` | Rejected: “requires the interactive shell”, exit 2 | Available as documented |
| Confirmations | Prompt on stdin unless `--yes`; EOF counts as “no” | `LineEditor` prompt for the same question |
| Auth failure | Report and exit | Enter automatic login, never replay the command |

The reason for the asymmetry: a script must fail loudly rather than wait for
a human, while an interactive operator should not lose their session because
a token expired mid-task.

### 6.3 Sections and prompts

```text
pce>                 Root / Public      every command is legal here
pce(vm)>             enter vm           inventory verbs resolve to vm *
pce(vdi)>            enter vdi          inventory verbs resolve to vdi *
pce(template)>       enter template     verbs resolve to vdi template *
pce(setting)>        enter setting      mutations (still root-only) live here
```

- `enter <section>` performs **no backend call** and grants **no privileges**.
  It is a routing and presentation change only.
- `exit` from `template` returns to `vdi` (the historical hierarchy);
  from `vm`, `vdi`, `setting` and `root` it returns to `root`, and at root
  it exits the shell.
- `end` jumps to root from anywhere; `quit` exits from anywhere.
- `list` is the current family's listing; `info <id>` is the detail view
  (for VDI it is an alias of `status <id>`).
- Power verbs are **never** scoped to a “currently selected” object: every one
  of them requires an explicit identifier. There is no implicit target.
- Public commands (`cluster`, `version`, `whoami`, `logs status`,
  `config show`, `help`, `history`, `cache status`, navigation) work in
  every section without `enter`.
- `do <command>` is a compatibility prefix for Public commands only. It does
  **not** bypass scope rules: `do vm stop 1` inside `pce(vdi)>` is still
  rejected.

### 6.4 Validation pipeline

Validation is pure: it inspects the catalog and the token list, never the
backend, and never prints. That is what makes it safe to call from Tab.

```text
validate(args, shell):
  walk tokens, maintaining `path`
   * token is a legitimate child of `path` in the catalog? -> extend path
   * spec at `path` accepts positional args (maxArgs > 0)?  -> stop walking
   * otherwise -> classify the mismatch:
        leading '-' at root  -> Unknown option  (+ flag candidates)
        at root              -> Unknown command (+ aliases + candidates)
        deep in the path     -> Unknown command (+ candidates)
  then:
    no spec, or incomplete path        -> Incomplete command
    shellOnly and not shell            -> Requires interactive shell
    power verb: exactly 1 target, <=1 flag, flags only --yes/-y
    logs level: value must be info|debug
    config set (shell): key must be a known key; enum values checked
    arity outside [minArgs..maxArgs]   -> Usage: <path> <arguments>
```

Spelling suggestions are computed with **Optimal String Alignment** distance
(adjacent transpositions count as one edit) over the *local* candidate set,
bounded to candidate words of ≤64 characters and at most five printed
candidates. Two behaviours follow from the ranking:

- If the typed prefix is a genuine prefix of candidates, only prefix matches
  are listed — `sta` in the VM section says `Candidates: start status`.
- Otherwise near-misses are listed — `stpo` says `Candidates: stop`.
- **Nothing is ever auto-corrected or executed.** The message ends with
  `Nothing executed; use the full command or Tab.` and the exit code is `2`.

### 6.5 Aliases

Two shortcut tokens exist and are invisible to `help`:

| Alias | Expands to |
|---|---|
| `vm-status` | `vm status` |
| `vm-info` | `vm info` |

They are applied by `CommandCatalog::normalize` (and again by `CliApp`,
which is idempotent) so the rest of the program only ever sees canonical
paths. Section-local verbs (`list`, `status`, `info`, six power verbs) are a
*different* mechanism: they are translated into canonical paths by
`CommandCatalog::inSection` using `shellPaths`, and only inside the matching
section.

### 6.6 Help: three distinct behaviours

| Invocation | What is shown |
|---|---|
| `help` (root) or `help --help`/`-h` | Public commands, then a usage/options/examples banner |
| `?` at root | Public commands only (the root *is* the Public section) |
| `?` inside vm/vdi/template/setting | **Only that section's** commands, plus a one-line reminder that `help` also shows Public commands |
| `help` inside a section | That section first, then Public commands |
| `<command> ?` / `help <command>` | Targeted help for that path, including cross-section paths |
| `commands` | All five categories, always |
| `do ?` | The Public/root overview |

Help never contacts the backend and never mutates configuration; `help
config set` prints the supported keys and ranges.

---

## 7. Authentication and session lifecycle

### 7.1 Model

The platform authenticates with a **token** obtained from `sbell user login`
and presented on every later call. PCE stores that token per
operating-system user and reloads it for **every** backend command. There is
no long-lived session object, no refresh token and no background renewal.

```text
   pce login <user>
        |
        |  password read with echo disabled; never on argv, never in history
        v
   Login::authenticate()  ->  Process::run({sbell user login <params>})
        |
        |  parse <status>; token is the content of <description>
        v
   TokenStore::save(token)   atomic, 0600, private directory (7.3)
        |
        v
   "Login successful"      exit 0
```

Every subsequent backend command starts with `TokenStore::load()`. A missing
or empty token raises `TokenUnavailable`, which is the *only* signal that
means “you are not logged in”.

### 7.2 Where re-authentication happens

| Context | On `TokenUnavailable` / `SessionExpired` |
|---|---|
| One-shot CLI | Print `Not logged in…` or `UnAuthorized…`, exit `1`. No prompt. |
| Shell, command time | Invalidate cache and history, reset to root, enter the login flow |
| Shell, after a successful login | Continue; **the failed command is not replayed** |
| Shell, startup probe | Failures of *local* or *transport* origin exit with the token retained |

The “never replay” rule is deliberate: a power action that returned
`UnAuthorized` may still have reached the scheduler, so the final state is
unknown and re-sending it blindly is unsafe (§9.6).

### 7.3 Token storage contract (Linux)

Path: `$HOME/.config/pce/token`. `HOME` is the trust anchor; there is no
environment override for the path and no shared token between accounts.

```text
save(token):
  1  open(HOME, O_DIRECTORY | O_NOFOLLOW)
       owner must be euid; not group/world-writable
  2  mkdirat(".config", 0700) if absent   -- no symlink; owner euid
  3  mkdirat("pce", 0700)                 -- tightened to 0700 if present
  4  openat("pce", O_DIRECTORY | O_NOFOLLOW)
  5  try up to 128 names ".token-<pid>-<n>"
       O_CREAT | O_EXCL | O_NOFOLLOW, mode 0600      staging file
  6  fchmod 0600; write the token + "\n"
       EINTR-safe loop; short writes handled
  7  fsync(staging)
  8  close(staging)                       exactly once (never retry EINTR)
  9  renameat(staging -> "token")         <<< COMMIT POINT
 10  fsync(the "pce" directory)
```

Guarantees and their limits:

- A reader always sees a complete old or a complete new token, never a
  truncated one.
- Any handled failure **before** the rename leaves the previous token intact
  and removes the staging file.
- A directory-sync failure **after** the rename reports explicitly that the
  token was replaced but crash durability is uncertain — there is no unsafe
  rollback that could overwrite a concurrent successful login.
- A pre-existing symlink or hard link at `token` is replaced, never written
  through.
- An uncatchable `SIGKILL` can leave a private `.token-*` file; such files are
  never reused or followed. Concurrent successful saves are
  last-rename-wins.
- `clear()` unlinks the token and treats `ENOENT` as success. `logout` does
  **not** claim to revoke anything on the server.

### 7.4 Shell token-change detection

At every prompt boundary the shell compares `TokenStore::revision()` — a
stat-based tuple of `dev:ino:size:mtime_ctime` — with the value it last saw.
If it changed, the completion cache and history are cleared and the token is
revalidated before the next command. This is a boundary check, not a file
watcher: there is no polling loop, no inotify subscription and no
per-keystroke disk I/O.

---

## 8. Backend access layer

### 8.1 The one external dependency

`sbell` is resolved through `PATH` by `posix_spawnp`. The argument vector is
always:

```text
sbell <module> <operation> <params-xml> <token>
```

| Purpose | module | operation | params |
|---|---|---|---|
| Inventory | `user` | `objects` | `<params><query>/objects/object/*[type[text()='<T>']]</query></params>` |
| Login | `user` | `login` | `<params><username>U</username><password>P</password></params>` |
| Identity probe | `user` | `whoami` | empty |
| Power action | `vm` | `start`/`stop`/… | `<vm_key>UUID</vm_key>`, or a `<vm_start>` block for `start` |

The binary name, module names, operation names and object type strings live
in one header, `include/pvm/sbell/Constants.hpp`. Changing a protocol string
anywhere else is a defect.

> **Security note.** The token is passed as a process argument because that is
> the vendor client's interface. Any local user able to read the process table
> during that window can see it. PCE does not change this protocol; restrict
> host access accordingly, and never run PCE on a multi-tenant box you do not
> trust.

### 8.2 Process execution

```text
Process::run(argv)  ==  Process::runBatch({argv}, 1)

runBatch(commands, limit, onStarted, onFinished):
  install SIGINT/SIGTERM/SIGHUP handlers  (flag only, no I/O inside)
  while completed < total:
      while running < limit and queue not empty:
          cancelled?  -> throw ProcessInterrupted
          onStarted(index) -> parent span id
          pipe2(O_CLOEXEC); dup both ends above stdio; read end O_NONBLOCK
          posix_spawnp with: stdout+stderr -> pipe, own process group
      poll(all read ends, 10 ms)
      for each readable/hung-up/errored fd: drain up to 8 x 8 KiB slices
      for each child: waitpid(WNOHANG)
          when reaped and pipe closed: record result, free slot, onFinished(i)
  cancelled? -> throw ProcessInterrupted
```

Design properties:

| Property | Why it matters |
|---|---|
| `stdout` and `stderr` are merged into one pipe | sbell writes diagnostics to stderr; the parser sees one stream. `response_bytes` therefore counts both. |
| Non-blocking read ends + `poll` | A verbose response cannot starve sibling queries; waiting on one child never blocks another on a full pipe. |
| Bounded read slice per visit (8 × 8 KiB) | Fair progress across children. |
| One process group per child | Cancellation kills the child *and* its descendants. |
| Signal handler sets a flag only | No allocation, locking or logging in async-signal context. |
| `waitpid` reaping on every path, incl. destructor | No zombies, no orphaned queries after an exception. |
| `fd`s are `O_CLOEXEC` | Children cannot inherit the logger or sibling pipes. |
| No timeout, no retry | Stated limitation: a hung backend can still block a command (§19). |

Completion is observed after output drain and child reaping; when stdout
closes before the process exits, `poll` uses a 10 ms tick, so reported
durations are *client-observed*, not kernel execution times.

### 8.3 Bounded query concurrency

Inventory reads are the only batched work. `vdis` needs six read-only
queries (five desktop families plus templates); `vm` needs one.

```text
 queue:  [desktop] [lite] [app] [clone] [link] [template]
 limit:  3

   slot 1  ---- desktop ----+---- clone  ----+
   slot 2  ---- lite -------+---- link   ----+
   slot 3  ---- app --------+---- template --+

   A free slot is refilled the moment a child exits and its
   output is collected. No wave barrier. No worker threads.
   Responses are returned in REQUEST order, not completion order.
```

- Default limit **3**, range **1..6**, selectable per invocation with the
  `--query-concurrency` prefix option.
- **Result order is the request order**, never the completion order. Row
  numbers therefore match what the user saw regardless of scheduling.
- The limit bounds *process count*, not payload size: several XML responses
  are retained in memory before parsing.
- Power actions are **never** batched or parallelised (§9.4).

### 8.4 Response classification — the single authentication check

`sbell` signals an invalid session by emitting `<what>UnAuthorized</what>`
or `<errno>39</errno>`. `SbellClient::classify` is the **only** place that
looks for these markers, in this order:

| Condition | Result |
|---|---|
| UnAuthorized / errno 39 markers | `throw SessionExpired` |
| exit code ≠ 0 | `throw BackendFailure(processExitFailed(n))` |
| empty output | `throw BackendFailure(emptyBackendResponse())` |
| otherwise | return the raw payload; success = contains `<status>success</status>` |

Commands never sniff strings and never inspect `what()` to decide whether to
re-authenticate. That rule is what keeps the shell's session logic correct
when wording changes.

### 8.5 What “success” means

`SbellClient::isSuccess` is a substring test for `<status>success</status>`.
It is intentionally shallow because the payload schema is the vendor's. A
payload that is not success is **shown to the user verbatim** and produces
exit code `1`:

```text
Error: <response><status>error</status><reason>...</reason></response>
```

This preserves the backend's own diagnosis instead of inventing a
paraphrase.

### 8.6 The inventory acceptance boundary

`InventoryXml::read(xml, objectTag)` is a structural gate, not a general XML
parser. It accepts the tag-only format sbell emits and rejects everything it
cannot prove:

| Check | Failure mode |
|---|---|
| Exactly one response-level `<status>` with value `success` or `error` | malformed |
| Balanced tags; nesting capped at 128; no stray text outside the root (text after a closed response is tolerated because stdout/stderr are merged) | malformed |
| Complete object blocks for the requested tag; no `pvm_*_obj` of an unexpected type | `unexpectedInventoryObject` |
| Unique direct-child `<uuid>` and `<name>` per object; UUID lexical shape and length bound | `invalidInventoryIdentity` |
| No nested object record inside another record | malformed |
| Comments, single CDATA scalars, XML declaration, self-closing tags | supported |
| Attributes, namespaces, DTDs, processing instructions, entity expansion | **rejected** |

A success response with zero records is a valid empty inventory. A malformed
response throws `InventoryParseError` (a `BackendFailure`, not a session
failure), which:
- **never** populates the completion cache with partial data,
- **never** allows a power action to proceed on partial results,
- does not discard the local token.

### 8.7 Family policy for desktops

Desktops are five object families under the same endpoint. Which ones are
required is explicit metadata, not position in a list:

| Family type | Requirement | On application-level failure |
|---|---|---|
| `pvm_desktop_virtual_desktop` | **required** | whole desktop inventory fails |
| `pvm_desktop_lite_virtual_desktop` | optional | skipped, `complete=false`, warning logged |
| `pvm_desktop_app_virtual_desktop` | optional | skipped, warning |
| `pvm_desktop_clone_virtual_desktop` | optional | skipped, warning |
| `pvm_desktop_link_virtual_desktop` | optional | skipped, warning |
| `pvm_desktop_template` | separate result | required for template commands; best-effort names for the desktop table |

Transport failures (process exit, empty response, unauthorized) remain
**fatal for the whole batch** regardless of which family they belong to.
Array order controls only row numbering.

---

## 9. Target resolution and power actions

### 9.1 Identifier grammar

Any command that names one object accepts the same three shapes, resolved in
this fixed order:

```text
  1. ROW NUMBER      digits only, 1..N of the current listing
  2. UUID            full UUID (case-insensitive), or a prefix of 8+ chars
  3. NAME            exact match, then case-insensitive match

  Ambiguous match  -> error listing every candidate (#, name, UUID)
                      "Use the row number or the full UUID."
  No match         -> "No <noun> matches '<id>'." + hint to list
  Out of range     -> "No <noun> with number <id> (available: 1..N)."
```

Notes that prevent surprises:

- An all-digit id that is out of range but is ≥8 characters long *also*
  attempts the UUID path, because hex UUID prefixes can be all digits.
- Names with spaces must be quoted: `pce vm info "Database Server"`.
- Resolution is per command family. A **name** never resolves across
  families, so two objects with the same name cannot be confused. A
  **UUID-shaped** id does search globally (§9.2).
- Row numbers are a *view* concept: they follow backend order and can change
  between two inventories. For anything scripted or repeated, use the UUID.

### 9.2 Scoped versus global resolution

```text
  an id given to vm stop / vdi stop / vdi template stop
              |
              v
    looks like a UUID (8+ hex/dash) and not a row number?
              |
      +---------------+
      |               |
      no              yes
      v               v
      scoped resolve:      global search:
      own family only.     own family first, then
      Row number, exact    the other families; UUIDs
      or case-insensitive   are unique across families.
      name.                No match anywhere falls back
                           to the scoped resolve, so a
                           name that looks like a UUID
                           still works, and the error
                           stays family-specific.
```

This is why `pce vm stop <desktop-uuid>` works, and why a name can never
silently address the wrong family. The other families are fetched **only**
when the id actually needs the global search, so number/name actions still
cost one query. Template lookup during a global search is best-effort: a
failed template query logs a warning and simply leaves templates out.

### 9.3 Why the pipeline re-reads inventory

Every power action performs a **fresh inventory read** before resolving the
target, even if the operator has just seen a table. Consequences:

- A stale row number cannot address a recycled object: the number is
  re-resolved against current backend order.
- The confirmation prompt shows the *current* name and number of the object
  that will be affected, which is the operator's last chance to notice a
  change.
- Tab completion feeds only the *text* of the command; it never supplies
  authority or bypasses this path (§12.6).

### 9.4 The power-action pipeline

```text
 VMActionCommand / VDIActionCommand / VDITemplateActionCommand
        |
        | 1. fetch own family (batched for VDI/template)
        |    failure payload -> carried forward, not swallowed
        v
 PowerActionRunner::execute(own, fetchFailure, action, id, assumeYes)
        |
        | 2. fetchFailure non-empty
        |      -> throw BackendFailure(raw); no action attempted
        |
        | 3. target resolution            ActionTargetResolver
        |
        | 4. log "action" span at INFO: action, family, target_uuid,
        |    confirmation mode
        |
        | 5. confirm unless --yes
        |    prompt: "<action> <Noun> #<n> '<name>'? [y/N] "
        |      "y" / "yes" (trimmed, case-insensitive) -> proceed
        |      anything else, EOF, Ctrl-C -> ActionCancelled
        |                                 ("Action aborted.")
        |
        | 6. ONE request:  sbell vm <action> <params> "$Token"
        |      start  -> <vm_start> with host=auto, version pinning
        |                off, exit_from_replicate=yes
        |      others -> <vm_key>UUID</vm_key>
        |
        | 7. response not success -> BackendFailure(powerRequestFailed(...))
        v
 "VM #1 'Oracle' - stop request succeeded (VM state not verified)"
```

Two deliberate properties:

- **The UUID sent to the backend is the one resolved from a fresh server
  response**, never the operator's literal text. So a name can never be
  mis-transcribed and a row number can never be off-by-one at the wire.
- **The success message says “state not verified”.** PCE does not poll, does
  not retry and does not claim the VM is off/started. The request was
  accepted; the authoritative state is whatever `pce vms` shows next.

### 9.5 Confirmation semantics

| Input | Result |
|---|---|
| `y`, `Y`, `yes`, `YES`, surrounding whitespace | proceed |
| `n`, empty line, any other text | cancelled, exit `1` |
| EOF (closed stdin / pipe) | cancelled — **scripts must pass `--yes`** |
| Ctrl-C at the prompt | cancelled; the shell returns to its prompt |
| `--yes` / `-y` on the command line | no prompt at all |

`--yes` is per command, never sticky. There is no global “assume yes”, no
implicit selected machine and no remembered answer.

### 9.6 Unknown outcomes

A request that was already sent may have been executed even if PCE reports a
failure or is interrupted:

- Ctrl-C during a request → children killed and reaped, exit `128+signal`
  (`130`), message `Interrupted while waiting for sbell; operation outcome
  may be unknown.`
- `UnAuthorized` → the session was invalid; the mutation may still have
  landed.
- A missing `action.finished` log record after a crash means *unknown*, not
  *failed*.

In all three cases the correct operator response is the same: re-read the
inventory (`pce vms`, `pce vdi status <id>`) before deciding what to do.

---

## 10. Output contracts

### 10.1 Inventory tables

Column widths are computed per run from the data, so tables stay aligned
without truncation. `#` is always the resolvable row number.

VM listing — `pce vms`:

```text
#  NAME    STATUS   vCPU  RAM(MB)  OS     UUID
-  ------  -------  ----  -------  -----  ------------------------------------
1  web-01  started     4     8192  linux  11111111-1111-1111-1111-111111111111
2  db-02   off         8    16384  linux  22222222-2222-2222-2222-222222222222

Total: 2 VM(s)  |  started: 1  |  off: 1
```

VM status — `pce vm status` adds live usage:

```text
#  NAME    STATUS   HOST  CPU%  MEM(MiB)  UUID
-  ------  -------  ----  ----  --------  ------------------------------------
1  web-01  started  n1    3.75      2048  11111111-1111-1111-1111-111111111111
2  db-02   off      -     0.00         0  22222222-2222-2222-2222-222222222222

Running: 1  |  Total: 2
```

Desktop listing — `pce vdis` (template name resolved from a second family,
falling back to the raw UUID, then `-`):

```text
#  NAME    TYPE   STATUS   USER  TEMPLATE  OS   vCPU  RAM   HOST  UUID
-  ------  -----  -------  ----  --------  ---  ----  ----  ----  ------
1  desk-a  clone  started  -     -         linux    4  4096  n1    3333...
```

The `UUID` column is always the full 36-character identifier, and the
trailing `Total: …` line is part of the real output; the sample abbreviates
both only so that it fits a printable page. Eleven columns can exceed a
print line width, so `vdis` is the one table that may wrap in a PDF — read
it from the terminal.

```text
Total: 1 desktop(s)  |  started: 1  |  off: 0
```

Template listing — `pce vdi template` adds `DISKS` (counted from the raw
XML) and `DESKTOPS` (how many desktops reference the template):

```text
#  NAME        OS  vCPU  RAM(MB)  DISKS  DESKTOPS  STATUS   UUID
```

Empty inventories are not errors at the table level; they print a single
localised sentence such as `No virtual machines found.` (exit `0`).

### 10.2 Detail views

`pce vm info <id>`, `pce vm <id>`, `pce vdi status <id>`, `pce vdi <id>`,
`pce vdi template <id>` print a two-column block. Empty fields are shown as
`-` rather than omitted, so a missing value is visibly missing (§14.4,
§14.5).

Structural sub-sections (disks, NICs, object links, runtime attachments,
policies, usage, quota) print a **count** and then one indented line per
element. Nothing is truncated and no password-bearing field is ever parsed
(§15.1). Desktop detail adds ownership (user, zone, template), console
settings, cluster flags (`auto_start`, `always_on`, active task, QEMU
version), session policy, usage counters and quota; templates share the same
formatter and simply skip the ownership/policy lines.

Example (`pce vm info web-01`):

```text
VM #1: web-01
  UUID          : 11111111-1111-1111-1111-111111111111
  Status        : started (cluster: ready), host node-a
  Enabled       : yes   HA: no
  Created       : 2026-01-14 09:21:07
  Modified      : 2026-12-11 18:44:02
  OS            : linux / 6.1 / x86_64
  Machine       : q35
  CPU           : 2 socket(s) x 2 core(s) x 1 thread(s) = 4 vCPU
  Memory        : 8192 MB
  Console       : vnc port 5901 (bind 127.0.0.1)
  Disks         : 1
    - root: disk on virtio/0, qcow2, 40.0 GiB
  NICs          : 1
    - eth0: virtio, 52:54:00:aa:bb:cc, vswitch default
  Live usage    : cpu 3.75%, mem 2048 MiB
  Object links  : 0
```

### 10.3 Machine-readable surfaces

PCE is designed for humans first; the stable machine surfaces are:

| Surface | Shape | Stability |
|---|---|---|
| `pce config show` / `pce logs status` | `key=value` lines | Stable keys (App. C) |
| `pce version` | `pce <semver>` | Stable |
| Log file | JSON Lines, one object per line | Stable event/field names (App. B) |
| Exit code | integer | Stable contract (App. A) |
| Tables | aligned text | Layout may evolve; parse the UUID column, not column offsets |

**Guidance for scripts:** use `--yes`, use UUIDs rather than row numbers, and
branch on the exit code and on `key=value` output — do not scrape table
columns.

---

## 11. Logging and configuration subsystem

### 11.1 Model

Logging is a **diagnostic record of what PCE did**, not an audit trail and
not a copy of the backend's data. It is synchronous, single-threaded, JSON
Lines, and it fails *open*: if the log sink is unavailable the command still
runs.

```text
  /etc/pce/config                 load, validate; absent => defaults
  --no-log / --debug (prefix)     override for THIS invocation only
             |
             v
  Logger::initialize(config, sessionId)
             |
             +-- openLogDirectory()    no symlinks, no "." or ".." parts
             +-- verify owner + mode   not group/world writable
             +-- open .pce.lock        O_NOFOLLOW, shared lock inode
             |
             +-- success -> active_ = true   (logging on)
             +-- failure -> inactive + ONE warning, command continues
```

If initialization throws, the logger closes itself, stays inactive, and
emits
**one** warning line per invocation:

```text
Warning: PCE logging unavailable; continuing without logs.
         Run 'pce logs status'.
```

That warning is a single low-level `write(2)` — no allocation, no recursion
into the logger, no exception.

### 11.2 Effective configuration resolution

| Step | Source | Effect |
|---|---|---|
| 1 | `/etc/pce/config` (missing → documented defaults) | base settings |
| 2 | unreadable/invalid config | logging disabled for this run + one warning; `config show` and `logs status` report the underlying error directly |
| 3 | `--no-log` | logging off for this invocation; no files opened or created |
| 4 | `--debug` | level forced to `debug` for this invocation — **does not** enable a disabled logger |
| 5 | shell session | prefix flags become session defaults; per-command prefix flags affect only that command |

Settings are re-read at every command boundary, so `logs enable` / `logs
level` / `config set` take effect on the next command without restarting the
shell. A command already running keeps its settings.

### 11.3 Record shape

Every record is one line of bounded JSON (full record ≤ 8 KiB; long text
fields are visibly truncated and the record carries
`"record_truncated":true`):

```json
{
  "timestamp": "2026-12-12T11:22:04.417Z",
  "level": "INFO",
  "event": "action.finished",
  "run_id": "0f3c9d...",
  "pid": 4242,
  "uid": 1001,
  "euid": 1001,
  "span_id": 11,
  "parent_span_id": 3,
  "session_id": "9ab1f2..."
  "action": "stop",
  "family": "VM",
  "target_uuid": "11111111-1111-1111-1111-111111111111",
  "state_verified": false,
  "outcome": "request_succeeded",
  "duration_ms": 8.618
}
```

- Timestamps are UTC RFC3339 with milliseconds.
- Durations use `steady_clock` (immune to NTP steps) and are inclusive per
  span; do not sum parent and child spans.
- `uid`/`euid` identify the **OS actor**, not the remote platform account.
- Records are appended under a shared `flock` (50 ms bounded wait). A writer
  verifies its descriptor still matches the active pathname after another
  writer rotates, and reopens if not. The lock inode is never rotated.
- Interrupted partial final records are truncated away before the next append.

### 11.4 Configuration file

Path `/etc/pce/config`, root-owned `0644`, directory root-owned `0755`,
maximum 16 KiB, `key=value` lines, `#` comments, duplicate keys rejected.
Validation is strict (`LogConfig::validate`): the directory must be
absolute, free of `.`/`..` components and control characters; the level must
be a known value; `max_bytes` and `archives` must be inside the ranges in
Appendix C.

Writes (`config set`, `logs enable|disable|level`) require **root**, take a
separate `.config.lock`, re-validate, probe the target log directory, then
atomically replace the file (temp file → `fsync` → `rename` → directory
`fsync`). Invalid values leave the existing configuration untouched.

### 11.5 Rotation and budget

Defaults keep **one active file plus five archives at 10 MiB each** = 60 MiB
of managed content in the active directory. Rotation is performed by PCE
inside the same lock; `.pce.lock` is never rotated. `logs status` reports
`directory_writable`, `managed_files`, `managed_bytes` and
`current_run_logging`.

> Do **not** add logrotate rules for these files: two owners of rotation will
> corrupt the sequence. Do not delete `.pce.lock` while PCE is running.

### 11.6 What is never logged

| Never logged | Because |
|---|---|
| Passwords, tokens, raw `argv` | Secrets; `argv` also carries the token |
| Full request/response XML | Unbounded, may contain operator-entered values |
| VM/desktop/template **names** | Free text chosen by users; the stable UUID is logged instead |
| Exception text | May embed backend payloads or paths |
| Keystrokes, Tab attempts, raw shell input | Not diagnostic, potentially secret |

Text that *is* logged is escaped to single-line ASCII JSON; non-ASCII bytes
become `\u00XX`. Only allowlisted metadata is passed to the logger — there
is no `log(anything)` for a developer to leak into.

---

## 12. Interactive shell subsystem

### 12.1 Why a hand-written shell

The shell is a **focused command REPL**, not an OS shell and not a Cisco IOS
emulator. There are deliberately no pipes, redirections, command
substitution, variable expansion, `!` escapes, batch languages or OS command
execution. Operators with that refusal are visibly refused (§13.3) instead
of silently getting something unexpected.

### 12.2 Startup sequence

```text
 InteractiveShell::run(settings, options)
   |- CommandHistory history; LineEditor editor(history);
   |- CompletionCache cache
   |- section = Root; options.shell = true
   |- options.sessionId = Logger::makeId()          (groups the session)
   |- options.inventory = cache; options.prompts = editor
   |- revision = TokenStore::revision()
   |- print banner (help / Tab / quit hints)
   |- log "shell.started"
   +- loop:
        |- token revision changed? -> clear cache+history, revalidate
        |- verifyToken? -> one read-only `sbell user whoami`
        |     Unauthorized -> needsLogin
        |     other failure -> exit, token retained
        |- needsLogin? -> login flow (username, hidden password, save token)
        |- read line (prompt + completer)
        |- record in history, parse, apply prefix options
        |- help / ? / commands        -> render help, no execution
        |- scope check (validateSectionVerb)
        |- local control (enter/exit/end/quit/cache/history)
        |- otherwise: translate section verb -> canonical,
        |             exactCommand = true,
        |             executeCommand(...) and observe outcome
        +- signal / auth bookkeeping, then next prompt
   |- cache.clear()
   +- log "shell.finished"; return exit code
```

### 12.3 Sections and routing

`CommandCatalog::inSection` translates a local verb into the canonical path
for the active section only:

```text
pce(vm)>       list      -> vms
               status    -> vm status
               info 1    -> vm info 1
               stop 2    -> vm stop 2
pce(vdi)>      list      -> vdis
               info 1    -> vdi status 1
               status 1  -> vdi status 1     (compatibility alias)
               stop 2    -> vdi stop 2
pce(template)> list      -> vdi template
               info 1    -> vdi template info 1
               stop 2    -> vdi template stop 2
```

An **explicit canonical path retains its identity** and is then
scope-checked: inside `pce(vdi)>`, `vm stop 1` is rejected with `This
command is available in the vm section. Use: enter vm. Nothing executed.`
before any backend call. Prefixing with `do` does not escape the rule.

### 12.4 Automatic authentication

At startup a present, non-empty token is validated with exactly one
read-only `sbell user whoami` (its XML is not printed and no inventory is
fetched).

| Situation | Behaviour |
|---|---|
| Token missing / empty / unloadable | Enter login flow |
| `whoami` returns `UnAuthorized` | Enter login flow |
| `whoami` fails for transport/process reasons | Print diagnostic and **exit**, keeping the token |
| Login succeeds | Save token, resume; if saving fails, stay out of the prompt |
| Login cancelled (Ctrl-C / Ctrl-D) | Exit the shell |
| `UnAuthorized` during a command | Clear cache+history, reset to root, enter login flow |
| `logout` | Return to the login flow |

In the login flow the password is read by a canonical-mode prompt with
`ECHO` cleared, capped at 4096 bytes; credentials and the username never
enter history or logs. There is no timed or background retry loop.

### 12.5 Editing, history and completion

| Feature | Behaviour |
|---|---|
| Up / Down | Session history (max 200 entries, 4096 bytes each, memory only) |
| Left/Right/Home/End, Ctrl-A/E/K/U/W | Standard editing; wrapped lines are rendered by display width, not bytes |
| Ctrl-C at a prompt | Discard the line, keep the shell |
| Ctrl-C at password/confirmation | Cancel the prompt, restore echo |
| Ctrl-D on an empty line | Exit the shell |
| Ctrl-C during sbell | Kill/reap children, report, return to prompt (startup validation exits instead) |
| SIGTERM / SIGHUP | Restore terminal, exit `128+signal`; children cleaned up |
| SIGWINCH | Redraw at the new width; no polling |
| Multi-line paste | Rejected as one command (bracketed paste honoured) |
| Oversized input | Rejected whole (>4096 bytes / >64 args); never executed truncated |

History policy: submitted lines are recorded **before** validation, so
errors are recallable. Excluded: blank lines, login/logout and their
arguments, unsafe UTF-8/control characters, and overflowed input. `history
clear` removes everything including itself. Up/Down read the same storage
that `history` prints — there is no second list inside the editor.

### 12.6 Tab completion, in detail

Tab is the only prefix-expansion mechanism, and it is strictly **local**.

```text
   Tab pressed with cursor at end of line
        |
        |- parse the line (partial mode); refuse if unsafe/incomplete
        |- complete only the LAST token
        |- one candidate            -> commit it into the buffer
        |- several candidates       -> commit only their common prefix
        |                              (never split a UTF-8 codepoint)
        +- no candidate             -> show a notice / menu, buffer untouched

   candidate sources, in order:
     flags (--debug/--no-log/--query-concurrency/--help/--version)
     canonical paths and section-local names visible in this section
     aliases (vm-status, vm-info, do)
     target names/UUIDs from the LOCAL snapshot for that family
     Setting values: logging keys, enums, info|debug, --yes on power verbs
```

Rules that follow from “local only”:

- Tab **never** calls sbell, never parses XML and never touches the
  filesystem. Networking in a completion callback is a design defect.
- A cold cache prints `Names are not loaded. Run list or refresh in the target
  section.` Manually typed names and UUIDs still work.
- Duplicate, case-colliding, row-number-shaped, UUID-shaped, option-shaped,
  control-character-bearing or oversized names are never offered as names —
  the UUID is offered instead, so an ambiguous name can never select an
  arbitrary machine.
- At most 20 candidates are printed; the cache itself is bounded at 4096
  entries / 512 KiB per family (VM, Desktop, Template are independent).
- A complete command shows `Command complete. Press Enter to execute.` — a
  *syntax* statement, not a server-side existence or permission check.
- Repeated Tab on unchanged input does not reprint the same menu; any edit
  resets that suppression.

**Enter always takes the normal execution path.** Stale completion cannot
skip inventory re-reading, target resolution or confirmation.

### 12.7 Cache inspection

```text
pce> cache status
VM: 2 suggestions, 168 accounted bytes, age 5s
Desktop: 1 suggestions, 96 accounted bytes, age 20s
Template: not loaded
```

Snapshots are advisory and replaced (never appended) by each successful
fetch. A failed optional family may leave the previous snapshot in place,
which is exactly why the age is displayed.

---

## 13. Error handling model

### 13.1 One catalog, one presentation boundary

All PCE-authored wording lives in `src/core/Error.cpp` (declarations and
exception types in `include/pvm/core/Error.hpp`). Builders are **silent**:
they allocate a string and return it. Only presentation boundaries print:

```cpp
Error::show(Error::authenticationRequired());      // stderr, newline
Error::show(Error::loginRequired(), std::cout);    // interactive notice
Error::showException(e);                           // "Error: " + what()
Error::showOnTerminal(msg);            // CRLF-safe, editor raw mode
```

This separation matters in two places: validation is also used by Tab and
must never print unexpectedly, and a thrown exception must not print twice
before the engine catches it. A source-level guard test
(`tests/ErrorCatalogPolicy.py`) forbids new inline diagnostic literals and
stray `cerr` output outside the catalog.

### 13.2 Typed control flow

| Exception | Meaning | Handled in |
|---|---|---|
| `ProcessInterrupted(signal)` | SIGINT/SIGTERM/SIGHUP during backend work | engine → `128+signal` |
| `ActionCancelled` | User declined or cancelled a prompt | engine → exit `1`, outcome `cancelled` |
| `TokenUnavailable` | No usable local token | engine → exit `1`; shell → login |
| `SessionExpired` | Backend said UnAuthorized | engine → exit `1`; shell → login |
| `BackendFailure(msg)` | Process failure / error payload / malformed data | engine → `Error: …`, exit `1` |
| `InventoryParseError` | Structural corruption (a `BackendFailure`) | as above; never partial data |
| `std::exception` | Anything else | engine → `Error: …`, exit `1` |

**Never** infer authentication state from message text; use the exception
type. That rule is what allows wording to change safely.

### 13.3 Representative diagnostics

| Situation | Message | Exit |
|---|---|---|
| Unknown command | `Unknown command. Candidates: stop. Nothing executed; use the full command or Tab.` | 2 |
| Ambiguous prefix | `Ambiguous command. Candidates: start status. Nothing executed; use the full command or Tab.` | 2 |
| Wrong arity | `Usage: vm stop <number-\|uuid-\|name> [--yes]` (shown without the hyphens) | 2 |
| Wrong section | `This command is available in the vm section. Use: enter vm. Nothing executed.` | 2 |
| Shell-only command in CLI | `This command requires the interactive shell.` | 2 |
| Unclosed quote (shell) | `Unclosed quote or trailing escape; nothing executed.` | 2 |
| Shell metacharacter | `Shell operators are not supported. Quote literal names containing special characters.` | 2 |
| Oversized input (shell) | `Input exceeds 4096 bytes; nothing executed.` | 2 |
| Not logged in | `Not logged in. Please run 'pce login <username>' first.` | 1 |
| Expired session | `UnAuthorized. Please run 'pce login <username>' first.` | 1 |
| Backend error payload | `Error: <response>…</response>` (verbatim) | 1 |
| `sbell` absent | `Error: 'sbell' executable not found in PATH` | 1 |
| Declined confirmation | `Error: Action aborted.` | 1 |
| Interrupted | `Error: Interrupted while waiting for sbell; operation outcome may be unknown.` | 130/143/129 |
| Logging not provisioned | `Warning: PCE logging unavailable; continuing without logs. Run 'pce logs status'.` | unaffected |

The last three input-parser diagnostics belong to the interactive shell, the
only component that splits a line into words. `argv` arriving from a script
or cron job is already split by the caller and is never re-parsed, so a quote
or a `;` in an argument is ordinary data there; an over-long argv simply
fails lookup and reports `Unknown command`. Every caller-visible string in
this table is a named function in `src/core/Error.cpp`; adding one there and
here is the whole change (section 13.4).

### 13.4 The rule for new code

1. Add a named declaration in `Error.hpp` and the full text in `Error.cpp`.
2. Throw it, or return it for validation — never print it there.
3. Let the existing boundary present it.
4. Add a test in `error-unit`; run `ctest` so the source guard also passes.

---

## 14. End-to-end walkthroughs

Each walkthrough names the exact components in order. These are the fastest
way to build a correct mental model; hands-on output is shown where it is
deterministic.

### 14.1 `pce --debug vm stop 3 --yes` (unattended power action)

```text
 1  main()                     last-resort exception guard installed
 2  runApplication             consumes --debug;
                               args = {vm, stop, 3, --yes}
 3  (not shell: TTY irrelevant)   ->  executeCommand
 4  normalize                  path already canonical
 5  prepareLogger              config loaded; level = debug;
                               "command" span opened
 6  validate                   power verb: 1 target, 1 flag -> ok
 7  route                      not help/logs/logout/refresh/shell
                               -> CliApp::run
 8  CliApp::run                alias expand (no-op);
                               SbellCommands::create("vm")
 9  VMCommand                  "stop" is a power verb
                               -> runPowerAction
10  TokenStore::load           token read (DEBUG auth.token_load)
11  VMActionCommand            ObjectsQuery::fetch -> 1 sbell query
12  queryObjects               1 query through runBatch(limit=3)
13  classify                   success; raw XML returned
14  parseVms                   InventoryXml gate, then N records
15  PowerActionRunner          own family only; id "3" is a row
                               number, so no cross-family fetch
16  IdentifierResolver         "3" -> index 2, or a range error
17  confirmation               skipped: --yes was supplied
18  sbell vm stop <vm_key>     exactly one backend request
19  message                    "VM #3 'X' - stop request succeeded
                               (VM state not verified)"
20  engine                     command.finish(success, 0);
                               Logger::close()
21  return 0
```

### 14.2 `pce vdis` (batched inventory read)

```text
 1-7   as above, command label "vdis"
 8    ListVDIsCommand::execute
 9    VdiQuery::fetchInventory
10    desktopTypes() + templateType()  -> 6 query types
11    queryObjects(6)                  -> "inventory.query_batch"
12    runBatch(6, limit = 3)           -> slots refilled as
                                          children exit
13    results in REQUEST order         -> row numbering stable
14    parseDesktopResponses            -> 5 families merged,
                                          required family first
15    parseTemplates                   -> separate result list
16    InventorySink (shell only)       -> cache snapshots for Tab
17    ListVDIsCommand::format          -> widths computed;
                                          template names resolved
18    "output.format" span; stdout; exit 0
```

### 14.3 `pce` on a TTY with a valid token

```text
 1  runApplication             args empty, stdin/stdout are TTYs
 2  InteractiveShell::run     banner, session_id, shell.started
 3  tokenRevision()           stat tuple recorded
 4  verifyToken               one `sbell user whoami` (read-only, silent)
 5  prompt "pce> "            LineEditor in raw mode, completions from catalog
 6  operator: enter vm         local control; section = Vm; no backend call
 7  prompt "pce(vm)> "
 8  operator: list             inSection -> vms -> executeCommand
 9  ... table ...              cache snapshot refreshed for Tab
10  operator: stop "Database" inSection -> vm stop "Database"
11  resolver                  exact name match -> #2
12  confirmation              "stop VM #2 'Database'? [y/N] "
13  operator: y                request sent; "state not verified" message
14  operator: quit             shell.finished; cache cleared; exit 0
```

### 14.4 A cold cache and a Tab press

```text
pce(vm)> info Da<Tab>
Names are not loaded. Run list or refresh in the target section.
pce(vm)> info Da
```

After `list` (or `refresh`), the same Tab inserts the quoted, complete name
and a trailing space; a second Tab then reports readiness:

```text
pce(vm)> info Da<Tab>
pce(vm)> info "Database Server" 
pce(vm)> <Tab>
Command complete. Press Enter to execute.
pce(vm)> info "Database Server" 
```

### 14.5 `pce vm info <id>` field by field

| Field | Source | Fallback when absent |
|---|---|---|
| `UUID`, `NAME` | object identity (mandatory) | parse fails — no partial record |
| `Status` | `virtual_machine/local_status` | `-` |
| `Enabled`, `HA` | `is_enabled`, VM-level `ha_enabled` | `-` |
| `Created`, `Modified` | `created_datetime`, `modified_datetime` | empty |
| `OS` | `os/type`, `os/version`, `os/architecture` | empty |
| `Machine` | `emulated_machine/type` | empty |
| `CPU` | `cpu/vcpu/{socket,core,thread}` → product | `0` |
| `Memory` | **first** `memory/size` (hardware, not live) | `0` |
| `Console` | `console/{type,port,bind_address}` | line omitted |
| `Disks` | `disk_manager/disk_list` `<disk>` blocks | `0` |
| `NICs` | `net_adaptor_list` `<net_adaptor>` blocks | `0` |
| `Live usage` | `vm_process/{cpu_usage,memory}` (0 while off) | `0` |
| `Object links` | `xobj_clist/xobj_connection` | `0` |

### 14.6 An expired session mid-shell

```text
 1  operator: list                 inventory request
 2  sbell answers UnAuthorized     -> SessionExpired
 3  engine                        exit 1;
                                   outcome.authenticationRequired = true
 4  shell                         cache.clear(); history.clear();
                                   section = Root
 5  shell                         "Authentication required."
 6  shell                         "Login required. Ctrl-C or Ctrl-D
                                   cancels and exits the shell."
 7  operator: <username> / password   LoginCommand -> TokenStore::save
 8  shell                         resumes at "pce> "; `list` was NOT replayed
```

---

## 15. Security, reliability and resource budgets

### 15.1 Security posture

| Area | Control |
|---|---|
| Secrets in transit | Password only via hidden TTY read; never on `argv`, never in history, cleared from the `getpass` static buffer after use |
| Secrets on disk | Token `0600` in a `0700` directory under an owner-verified `HOME`; atomic replace; symlinks/hard links refused |
| Secrets in logs | Tokens, passwords, argv, names, XML and exception text are never passed to the logger |
| Backend credentials in process lists | **Known limitation** of the sbell interface: the token appears in `argv` while a request runs. Restrict local process visibility. |
| Backend payload display | Error payloads are shown verbatim to the operator, so the operator sees exactly what the platform said — including any values the platform chooses to echo |
| Password-bearing XML | `admin_password`, `ard_password`, console passwords are never parsed into records, so they cannot be printed |
| Terminal injection | Prompts strip control characters from backend-supplied text; completion refuses control characters and unsafe UTF-8 |
| Privileged writes | Only logging configuration requires root; entering a section never grants privileges |
| Log directory | Rejects symlinked components, world-accessible directories, non-regular or multiply-linked files, and mismatched file groups |
| Token revocation | `logout` removes the **local** token only; it makes no claim about server-side revocation |
| Config tampering | `/etc/pce/config` must be root-owned, not group/world-writable, a single-link regular file, ≤16 KiB; a rejected file turns logging off rather than being partially applied |
| Symlink attacks on writes | Token, config and log writes use `O_NOFOLLOW`/`O_EXCL`, directory-relative `*at()` calls and atomic `renameat` |
| Shell injection | No `system()`, no shell is ever spawned; the only `exec` is `posix_spawnp` of `sbell` with an explicit argv |

### 15.2 Failure containment

| Failure | Containment |
|---|---|
| Backend hangs | No timeout by design (stated limitation); Ctrl-C cancels and reaps children; exit `130` |
| Backend returns garbage | `InventoryXml` rejects before publishing; completion cache untouched; no action taken |
| Optional desktop family fails | Skipped with a warning; `complete=false`; the table still renders |
| Logger unavailable | One warning; command proceeds (fail-open) |
| Logger contention > 50 ms | Logging disabled for that invocation; command proceeds |
| Crash after a token rename | Documented as “replaced, durability uncertain” |
| `SIGKILL` during token save | Private `.token-*` file may remain; never reused or followed |
| Partial log line after a killed writer | Next writer truncates to the last complete record |
| Concurrent rotations | Serialised by `flock`; descriptors revalidated against the pathname |

### 15.3 Resource budgets

| Resource | Bound | Enforced in |
|---|---|---|
| Input line | 4096 bytes | `InputParser::maxLineBytes` |
| Arguments per command | 64 | `InputParser::parse` |
| History entries | 200 (≤4096 bytes each), memory only | `CommandHistory::maxEntries` |
| Completion snapshot per family | 4096 entries / 512 KiB accounted | `CompletionCache` |
| Displayed candidates | 20 | `CommandCatalog::complete` |
| Concurrent inventory children | 3 default, 1..6 range | `--query-concurrency` |
| XML nesting depth | 128 | `InventoryXml::scan` |
| Log record | 8 KiB | `Logger` |
| Log file / archive count | 16 KiB–1 GiB / 0–20 | `LogConfig::validate` |
| Configuration file | 16 KiB | `LogSettings::load` |
| Password prompt line | 4096 bytes; confirmation line 64 bytes | `LineEditor::readPrompt` |

There is **no** idle polling, timer, worker thread, daemon, plugin loader or
background job anywhere in the process.

---

## 16. Extension guide

### 16.1 Add a new backend-backed command (e.g. `vm migrate`)

| Step | File | What to do |
|---|---|---|
| 1 | `include/pvm/cli/CommandCatalog.hpp` | Nothing — the spec struct already covers it |
| 2 | `src/cli/CommandCatalog.cpp` | Add a table row: path, section, group, arguments, arity, and `power`/`target` flags as appropriate |
| 3 | `include/pvm/cli/XCommand.hpp`, `src/cli/XCommand.cpp` | Implement `BaseCommand::execute()`; call an existing query or service, return a `std::string` |
| 4 | `src/cli/VMCommand.cpp` | Route the verb to the new command class |
| 5 | `CMakeLists.txt` | Add the new `.cpp` to the `pvm_core` source list |
| 6 | `src/core/Error.cpp` + `.hpp` | Add any new user-facing wording; word it before you write the code |
| 7 | `tests/CatalogUnit.cpp` | The sample-argument loop picks the new row up automatically; extend if it has special validation |
| 8 | `docs/architecture.md` §6, App. B/C | Update the tables this document derives from the catalog |

Rules to keep the architecture intact:

- **Never** put XML parsing, process spawning or prompting into a command
  class; call `ObjectsQuery`, `VdiQuery`, `SbellClient`, `Process` or a
  service.
- **Never** print from a query, a builder or a service. Return a string or
  throw.
- **Never** add a second source of truth for command names, flags, help text
  or completion candidates. The catalog is that source.
- **Never** fetch inventory from a completion callback.

### 16.2 Add a shortcut alias

One line in `kAliases` (`src/cli/CommandAliases.cpp`):

```cpp
{ {"vm-status"}, {"vm", "status"} },
```

Aliases are intentionally absent from `help`, but Tab offers them and
validation accepts them.

### 16.3 Add a section-local verb

Add the local spelling to the `shellPaths` vector of the existing catalog
row (`local = { {"list"} }` in the `add(...)` call). Translation to the
canonical path is automatic; no new handler and no new validation rule are
needed.

### 16.4 Add a diagnostic

Add a declaration in `Error.hpp` and the exact text in the section of
`Error.cpp` that matches its subject — then throw or return it (§13.4). Run
`ctest`; `error-catalog-policy` will fail if you inline a literal elsewhere.

### 16.5 Add a completion source

Extend `CompletionCache` (bounded, family-indexed) and feed it from an
`InventorySink` call at a **parsed-result boundary** only. Do not add a
query, a timer or a filesystem read to the completion path.

---

## 17. Operations runbook

### 17.1 First-time provisioning

```bash
# 1. Build and test
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

# 2. Install binary, docs, and the provisioning script
sudo cmake --install build --prefix /usr/local

# 3. Provision shared logging (idempotent; repairs permissions on re-run)
sudo bash scripts/setup-logging.sh --user manage

# 4. Verify as the operator account, in a fresh login session
pce config show
pce logs status
pce login <username>
pce vms
```

The provisioning script does **not** create the account, install the binary,
call sbell, change VM state or touch tokens. Run it while CLI activity is
low.

### 17.2 Daily checks

```bash
pce logs status          # directory ready? managed bytes within budget?
pce config show          # enabled, level, path, budget
pce cluster              # node state, release, load, memory, root disk free
id manage                          # group membership
ls -ld /var/log/pce                # directory mode must be 2770
```

### 17.3 Troubleshooting matrix

| Symptom | Likely cause | Action |
|---|---|---|
| `Warning: PCE logging unavailable…` | `/var/log/pce` missing/unprovisioned, or the account lacks the log group | Run `logs status`; re-run the provisioning script; log out/in |
| `Error: Logging configuration must be owner-controlled and not group/world writable` | config file or directory permissions drifted | Restore root ownership and `0644`/`0755` |
| `Not logged in…` | no token for this OS user | `pce login <user>` |
| `UnAuthorized…` | server-side session expired | `pce login <user>` again |
| `Error: 'sbell' executable not found in PATH` | vendor client not installed for this account | install `sbell` / fix `PATH` |
| `Malformed or unsupported inventory XML; no records published.` | backend schema change or truncated transfer | capture the raw response with the vendor tool; do not patch the parser by guessing |
| `No VM with number 9 (available: 1..4).` | row number changed since you looked | `pce vms`, then use the UUID |
| `Ambiguous identifier …` | duplicate names | use the row number or the full UUID |
| `This command requires the interactive shell.` | `cache`/`history` used in a script | use `pce` interactively, or a different command |
| Confirmation prompt blocks a script | no `--yes` | add `--yes` (EOF is treated as “no”) |
| Exit `130` after Ctrl-C | operator cancelled during a request | re-read inventory; the outcome may be unknown |
| Command runs but “state not verified” | by design: PCE does not poll | verify with `pce vms` / `pce vdi status <id>` |

### 17.4 Log triage

```bash
tail -f /var/log/pce/pce.log
jq 'select(.event == "command.finished")' /var/log/pce/pce.log
jq 'select(.event == "action.finished")' /var/log/pce/pce.log
jq 'select(.level == "WARN" or .level == "ERROR")' /var/log/pce/pce.log
jq 'select(.run_id == "RUN_ID")' /var/log/pce/pce.log
```

Use `inventory.query_batch.finished.duration_ms` for batch wall time and
`command.finished.duration_ms` for the whole command. Do not add sibling
request durations to estimate the total — they overlap.

### 17.5 Changing the log directory

```bash
sudo bash scripts/setup-logging.sh --user manage \
     --directory /var/log/pce-custom
sudo pce config set logging.directory /var/log/pce-custom
pce logs status            # as manage, fresh session
```

Old logs stay where they were; nothing is moved or deleted. Pick a dedicated
directory on a **local** filesystem.

### 17.6 Disabling logging temporarily or persistently

```bash
pce --no-log vm status     # this invocation only; also non-root
sudo pce logs disable      # persistent; root only; later invocations
sudo pce logs enable
sudo pce logs level debug  # persistent; does not enable a disabled logger
```

---

## 18. Testing and verification

### 18.1 Suites

| Suite | Kind | Covers |
|---|---|---|
| `history-unit` | C++ | Policy, bounds, recall/draft navigation |
| `inventory-unit` | C++ | Malformed/truncated/mismatched XML, nested identities, empty results, optional numeric fields, no partial cache publication, family policy reordering, deterministic numbering |
| `catalog-unit` | C++ | Unique paths, handler construction for every backend root, aliases, section translation, target family and power metadata parity |
| `token-store-unit` | C++ (Linux) | Linker-injected syscall faults: short writes/EINTR, permission/write/sync/close/rename failures, post-rename sync, symlinks/hard links, SIGKILL before commit, concurrent readers |
| `error-unit` | C++ | Wording, presentation, typed exceptions, real resolver/parser/catalog producers |
| `shell-unit` | C++ | Parser, catalog and cache behaviour under the shell rules |
| `parse-smoke-offline` | C++ | Saved response fixture through the real parsers/formatters |
| `error-catalog-policy` | Python | Source guard: no inline diagnostics or stray `cerr` outside the catalog |
| `logging-integration` | Python | Failures, cancellation, timings, redaction, disabled modes, path changes, rotation, concurrent writers, bounded records, partial writes, unsafe links, configuration validation |
| `query-concurrency` | Python | Limits 1/3/6, unchanged output and numbering, span parents, large stdout/stderr, failure classes, signal cleanup, exactly one action |
| `shell-pty` | Python | Real PTYs: quoting/UTF-8, Tab, no extra sbell calls, snapshots, duplicates, help, history, Ctrl-C/D, password non-echo, auth invalidation, paste limits |
| `logging-setup-syntax` | Bash | `bash -n` on the provisioning script |
| Benchmarks | Python | `LoggingBenchmark`, `QueryBenchmark`, optional `LoggingPrivileges` |

All integration suites use a **fake `sbell`** and temporary HOME/config/log
directories. No live VM, no real system configuration and no network access
is required.

### 18.2 Commands

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

# Optional, deeper checks
python3 tests/QueryBenchmark.py build/logging-test-driver
python3 tests/LoggingBenchmark.py build/logging-test-driver
sudo build/token-store-unit          # same token tests as root
shellcheck scripts/setup-logging.sh
```

### 18.3 What a green run does and does not prove

It proves the client-side contracts in this document against a **simulated**
backend. It does **not** prove compatibility with a particular deployed
sbell version: that requires a rollout test on the target host, starting
with `--query-concurrency 1` if the backend serialises sessions (§8.3).

---

## 19. Known limitations and non-goals

### 19.1 Deliberate non-goals

These are design decisions, not missing features:

| Non-goal | Reason |
|---|---|
| OS shell features (pipes, redirection, substitution, variables, `!`) | The shell must not become an execution surface |
| Plugin system, daemon mode, REST API, GUI | One binary, one purpose, auditable surface |
| Cross-platform build | POSIX process control and Linux token semantics are the contract |
| Client-side inventory cache used for actions | Would allow acting on stale data |
| Post-action polling or retry | Would claim knowledge PCE does not have |
| Combined multi-family server query | The backend contract for combined XPath is unverified; per-type queries are unchanged |
| Background logger thread | Simplicity and deterministic ordering under `flock` |
| Configurable network timeouts | Not specified by the vendor client; `Ctrl-C` is the cancellation mechanism |

### 19.2 Known limitations

| Limitation | Impact | Mitigation |
|---|---|---|
| Token visible in the child's `argv` | A local user who can read the process table during a request can see it | Restrict host access; do not run on untrusted multi-user hosts |
| No request timeout | A hung backend blocks the command | `Ctrl-C`; investigate the backend |
| Peak memory grows with concurrent responses | Several XML bodies retained before parsing | Lower `--query-concurrency` |
| XML reader is tag-only | Attributes/namespaces/DTDs/entities are rejected | Capture the real payload and change the parser deliberately |
| Row numbers are order-dependent | Numbers can shift between reads | Use UUIDs in scripts |
| Logging is not tamper-proof | Group members can alter files | Treat the log group as trusted operators only |
| No per-record `fsync` | Recent records can be lost on power failure | Accept, or ship logs to durable storage outside PCE |
| `kill` runs as `sbell vm kill` | Real hypervisor semantics decide the effect | Verify state afterwards |
| CI proves client contracts only | Deployment-specific issues remain | Rollout test on the target environment |

---

## 20. Keeping this document true

This handbook is derived from the source, so it can be re-derived when the
source changes. Three cheap habits keep it honest:

1. **Catalog changes** → update §6.1 counts, §12.3 routing and Appendix C.
2. **New diagnostic** → update §13.3 and the Appendix B table if it is logged.
3. **New log event or field** → update Appendix B and §11.3.

Factual anchors used above, and how to re-check them:

```bash
# command count, section split, power/target counts
grep -c '^\s*add({' src/cli/CommandCatalog.cpp

# version string
grep -n 'VERSION =' include/pvm/cli/VersionCommand.hpp

# error catalog size
grep -c 'const char\* ' src/core/Error.cpp

# default concurrency and range
grep -n 'defaultQueryConcurrency' include/pvm/sbell/SbellClient.hpp

# resource budgets
grep -rn 'maxEntries\|maxBytes\|maxLineBytes\|maxRecord' include/pvm
```

If a number in this document disagrees with those commands, the source wins:
fix the document in the same change.

---

## 21. Glossary

| Term | Meaning |
|---|---|
| **PCE / `pce`** | PVM Control Engine, the binary and the project |
| **sbell** | The vendor command-line client PCE drives; the only external dependency |
| **Backend / platform** | The PVM service behind sbell |
| **Family** | A group of platform objects sharing one type string: VM, five desktop families, template |
| **Public command** | A command legal in every shell section (`Root` in the catalog) |
| **Section** | Shell navigation context: root, vm, vdi, template, setting |
| **Local verb** | Section-specific spelling such as `list` or `info` |
| **Canonical path** | The catalog path a command always normalises to, e.g. `vm stop` |
| **Row number** | 1-based position in a listing; resolvable but volatile |
| **Target resolution** | Mapping user input to exactly one backend object |
| **Power action** | `start`, `stop`, `pause`, `resume`, `reset`, `kill` |
| **Span** | A timed, named unit in the log with `span_id`/`parent_span_id` |
| **Fail-open logging** | Logging failures never block a command |
| **Commit point** | The `renameat` after which readers see the new token |
| **Snapshot** | Bounded local name/UUID list used only for Tab |

---

## Appendix A — Exit codes

| Code | Meaning | Typical cause |
|---|---|---|
| `0` | Success | Command completed; tables printed; action request accepted |
| `1` | Failure | Backend error payload, not logged in, unauthorized, cancelled, malformed inventory, `sbell` missing; also `logs status` reporting a fault (it exits `1` when logging is configured active but this run's sink is not) and `logs level`/`config set` rejected for lack of privilege |
| `2` | Usage / validation | Unknown command or option, wrong arity, wrong section, shell-only command in CLI, invalid global options, bare `pce`, `pce shell` without a TTY |
| `129` | `128 + SIGHUP` | Hangup during backend work |
| `130` | `128 + SIGINT` | Operator pressed Ctrl-C during backend work |
| `143` | `128 + SIGTERM` | Termination request during backend work |

Rules: exit codes are decided by the engine's typed catch blocks, never by
string matching. Exit `2` guarantees **nothing reached the backend**. Exit
`130`/`143`/`129` means the outcome of an already-sent request is unknown.

---

## Appendix B — Log event catalog

Levels: `INFO` always recorded when logging is enabled; `DEBUG` only when
the level is `debug`. Every span writes `<name>.started` and
`<name>.finished`, the latter with `outcome` and `duration_ms`.

| Event | Level | Key fields |
|---|---|---|
| `command` | INFO | `command`, `version`, `query_concurrency`, `exit_code` |
| `command.execute` | DEBUG | (nested dispatch span) |
| `inventory.fetch` | DEBUG | `family` or `family_type`, `query_index`, `response_bytes` |
| `inventory.parse` | DEBUG | `family`, `family_type`, `response_bytes`, `record_count` |
| `inventory.query_batch` | INFO | `query_count`, `concurrency_limit`, `response_failures` |
| `inventory.all_families` | DEBUG | `record_count`, outcome |
| `inventory.desktop_families` | DEBUG | `record_count`, outcome |
| `inventory.family_skipped` | WARN | `family_type` |
| `inventory.template_names_unavailable` | WARN | — |
| `inventory.desktop_counts_unavailable` | WARN | — |
| `inventory.template_search_skipped` | WARN | — |
| `cluster.parse` | DEBUG | `response_bytes` |
| `sbell.request` | INFO | `module`, `operation`, `family_type`, `query_index`, `response_bytes`, `response_success` |
| `process.sbell` | INFO | `query_index`, `process_exit_code`, `response_bytes`, `signal` |
| `auth.login` | INFO | duration only — no credentials |
| `auth.token_load` / `auth.token_save` | DEBUG | duration only — no token, no path |
| `action` | INFO | `action`, `family`, `target_uuid`, `confirmation`, `state_verified` |
| `action.prepare` | DEBUG | `action` |
| `target.resolve` | DEBUG | outcome |
| `target.fetch_other_families` | DEBUG | outcome |
| `confirmation.wait` | INFO | outcome (`cancelled` when declined) |
| `output.format` | DEBUG | duration |
| `logging.config_changed` | INFO | `key` (never the value) |
| `shell.started` / `shell.finished` | INFO | `session_id` grouping |

Common fields on every record: `timestamp`, `level`, `event`, `run_id`,
`pid`, `uid`, `euid`, `span_id`, `parent_span_id`, optional `session_id`.

---

## Appendix C — Configuration keys and limits

| Key | Values | Default | Who may change |
|---|---|---|---|
| `logging.enabled` | `true` / `false` | `true` | root (`logs enable/disable`, `config set`) |
| `logging.directory` | absolute path, no `.`/`..`, no control chars, prepared securely | `/var/log/pce` | root |
| `logging.level` | `info` / `debug` | `info` | root |
| `logging.max_bytes` | 16384 – 1073741824 | 10485760 | root |
| `logging.archives` | 0 – 20 | 5 | root |

Derived: `logging.budget_bytes = max_bytes × (archives + 1)`.

Per-invocation overrides (no root, never persisted): `--debug`, `--no-log`,
`--query-concurrency 1..6`.

Source: `/etc/pce/config`, root-owned `0644`, ≤16 KiB, `key=value`, `#`
comments, duplicate keys rejected. Absent file = defaults. Invalid file =
logging disabled for that invocation with one warning.

---

## Appendix D — Source index

| Concern | Primary source |
|---|---|
| Process entry, exception guard | `src/main.cpp` |
| Mode selection, prefix options | `src/cli/Application.cpp`, `src/cli/CommandEngine.cpp` |
| Command transaction, exit mapping | `src/cli/CommandEngine.cpp` |
| One-shot dispatch | `src/cli/CliApp.cpp`, `src/cli/SbellCommands.cpp` |
| Command table, validation, help, completion logic | `src/cli/CommandCatalog.cpp` |
| Aliases | `src/cli/CommandAliases.cpp` |
| Per-command behaviour | `src/cli/*Command.cpp` |
| Power-action pipeline | `src/services/PowerActionRunner.cpp` |
| Cross-family resolution | `src/services/ActionTarget.cpp`, `src/core/IdentifierResolver.cpp` |
| Backend client, auth classification | `src/sbell/SbellClient.cpp` |
| Process spawning, batching, signals | `src/sbell/Process.cpp` |
| Query construction, VM parsing | `src/sbell/ObjectsQuery.cpp` |
| Desktop/template families and parsing | `src/sbell/VdiQuery.cpp` |
| XML acceptance boundary | `src/sbell/InventoryXml.cpp`, `src/core/Xml.cpp` |
| Login exchange | `src/auth/Login.cpp` |
| Token persistence | `src/auth/TokenStore.cpp` |
| Shell REPL | `src/shell/InteractiveShell.cpp` |
| Line editing adapter | `src/shell/LineEditor.cpp`, `third_party/linenoise/` |
| History | `src/shell/CommandHistory.cpp` |
| Completion snapshots | `src/shell/CompletionCache.cpp` |
| Input parsing | `src/shell/InputParser.cpp` |
| Logging sink | `src/logging/Logger.cpp` |
| Configuration | `src/logging/LogConfig.cpp` |
| All wording | `src/core/Error.cpp` |
| Provisioning | `scripts/setup-logging.sh` |
| Test suites | `tests/` |

---

## Appendix E — Rendering this document to PDF

The document is plain GitHub-flavoured Markdown with no HTML dependencies,
no generated images and no external links that matter for rendering. For a
professional PDF:

```bash
# Option 1 - Pandoc + LaTeX (best typography, real TOC)
pandoc docs/architecture.md \
  -o pce-architecture.pdf \
  --pdf-engine=xelatex \
  --toc --toc-depth=2 \
  -V geometry:margin=2cm \
  -V mainfont="DejaVu Sans Mono" \
  -V fontsize=10pt \
  -V colorlinks=true

# Option 2 - Pandoc + HTML intermediate (no LaTeX install needed)
pandoc docs/architecture.md -s --toc -f gfm -t html5 \
  -c https://cdn.jsdelivr.net/npm/github-markdown-css@5/github-markdown.css \
  -o /tmp/pce-architecture.html
# then print /tmp/pce-architecture.html to PDF from any browser
```

Practical notes:

- **Page size:** A4 or Letter both work; diagrams are at most 78 columns so
  they fit without horizontal overflow at 9–10 pt monospace.
- **Fonts:** diagrams are drawn with plain ASCII characters only, so they
  need no special glyph coverage; DejaVu Sans Mono and JetBrains Mono both
  work. No code block contains a character outside ASCII, so no fallback font
  is ever triggered and no glyph can render as a missing box.
- **Links:** in-repo links are relative (`logging.md`, `errors.md`); resolved
  links work in PDF only if the conversion includes those files, otherwise
  they appear as text, which is harmless.
- **Long tables:** Appendix B and the troubleshooting matrix may split across
  pages; `--toc` plus the section numbers keep them findable.
- **Template-based renderers.** Web converters sometimes treat the converted
  body as a template (Jinja, Django, Go, Handlebars) before printing it. This
  document therefore contains no double-brace, percent-brace or hash-brace
  sequence anywhere, including inside code fences, and no bare ampersand;
  every ampersand is written as the word "and". Keep it that way when
  editing: one literal pair of opening braces followed by a quoted string,
  as appears in a C++ initialiser list, is enough to make such a renderer
  abort with a template error.

---

*End of document.*
