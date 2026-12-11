# Central error catalog

All PCE-owned application diagnostic wording is maintained in
**`src/core/Error.cpp`**; declarations and exception types live in
**`include/pvm/core/Error.hpp`**. There is no message registry, numeric lookup
index, localization dependency or runtime configuration file.

## Finding the origin of a message

1. Search the visible text in `src/core/Error.cpp`.
2. Find its named function, for example `cannotReadLoggingConfig`.
3. Search the function name in `src` to locate its producers:

```bash
git grep -n 'Cannot read logging configuration' -- src/core/Error.cpp
git grep -n 'Error::cannotReadLoggingConfig' -- src
```

Parameterized messages keep their entire template in the same file. For
example `rowNumberNotFound(noun, id, count, listCommand)` assembles the row-number
error; `ambiguousIdentifier(...)` assembles the candidate list. The command
catalog still owns valid command paths/argument metadata and spelling rankings,
while `Error::commandUsage` and `Error::unknownInput` own their diagnostic wording.

## Producing versus displaying an error

Message construction is **silent** and has no logging or terminal side effects:

```cpp
throw std::runtime_error(Error::cannotReadLoggingConfig());
return Error::commandUsage(path, arguments);  // validation, not execution
```

At the existing presentation boundary, call the central display method:

```cpp
Error::show(Error::authenticationRequired()); // stderr + newline
Error::show(Error::loginRequired(), std::cout); // interactive notice
Error::showException(e);                     // "Error: " prefix + e.what()
```

This separation matters: validation is also used by Tab and must not print an
error unexpectedly, and throwing exceptions must not print a second copy before
the command engine catches them. Do not print inside message builders or
exception constructors. The line editor uses `Error::showOnTerminal` for CRLF
output in raw mode; ordinary diagnostics retain their original stdout/stderr
channels and newline behavior.

The fail-open logging warning uses `Error::showLoggingUnavailable()`: a single
low-level write, no allocation, no exceptions and no recursive logging. Its text
also lives in the catalog.

## Control flow stays typed

`TokenUnavailable`, `SessionExpired`, `ProcessInterrupted`, `ActionCancelled`
and `BackendFailure` retain their existing meanings. Their constructors are in
`Error.cpp`. Authentication retry, cancellation, process cleanup and exit codes
remain in the command engine/shell/services; changing wording must not change
those decisions. Never inspect `what()` to decide whether to reauthenticate.

The catalog includes authentication, parser, completion/validation diagnostics,
usage errors, empty inventory messages, target resolution, backend/process,
terminal, logging and configuration messages.

Not every output string is an application error template:

- Raw sbell failure responses and standard-library/system exception details are
  external text. They are still passed to `BackendFailure`/central display; their
  literal content cannot be predeclared in this file. Search the surrounding
  template or the exception type to locate those origins.
- Help tables, successful command results, prompts and structured log event/field
  names remain with their owners. Moving diagnostic text does **not** make it
  safe to log: do not add exception messages, passwords, tokens or XML to logs.
- The standalone Bash provisioning script, vendored editor and test-only failure
  messages are outside the C++ application's catalog. The provisioner must keep
  working before pce has been built or installed.

## Adding a diagnostic

1. Add a descriptive named declaration in `Error.hpp` and its full text/template
   in the appropriate section of `Error.cpp`. Fixed messages return `const char*`
   with `noexcept`; parameterized messages return `std::string`.
2. Call it from the producer; use an existing typed exception if appropriate.
3. Let the existing presentation boundary call `Error::show`/`showException`.
4. Add a test for formatting and behavior. `error-unit` tests presentation,
   typed exceptions and real resolver/parser/catalog producers.
5. Run CTest. `error-catalog-policy` guards common error-producing sites against
   inline diagnostic literals and direct `cerr` output outside `Error.cpp`.
   It is a lightweight source guard, not a full C++ parser; review other newly
   introduced user-facing diagnostics as well.

`InventoryParseError` derives from `BackendFailure` and distinguishes malformed
inventory from an optional family's explicit application-level error. Its
messages and the post-rename token durability warning also live in this catalog.
See [reliability.md](reliability.md) for their failure semantics.
