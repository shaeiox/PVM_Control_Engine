# Vendored linenoise

Source: https://github.com/antirez/linenoise
Pinned commit: a473823d74b93eab2ba83480df16ed37617493f2
License: BSD-2-Clause (see LICENSE and source headers).
Compiled into pce; no download or external runtime library is required.

PCE uses the fixed-buffer editing API (4096 bytes) and an application-owned
completion callback. UTF-8 editing, bracketed paste and terminal rendering are
provided upstream. Local changes are intentionally small:
- flag overflow instead of silently executing a truncated input;
- remove the temporary history entry on Ctrl-C;
- expose history-clear and edit-abort helpers for session/authentication cleanup;
- initialize/limit partial UTF-8 reads after interrupted input and validate
  continuation bytes before decoding (do not read beyond a truncated string);
- use ioctl/80-column fallback instead of blocking terminal cursor queries or
  unvalidated test environment width overrides;
- keep completion acceptance bounded to the caller's fixed buffer;
- commit the adapter's single completion/common-prefix replacement immediately
  on Tab instead of cycling through preview/original text. The adapter owns
  candidate display and repeated-menu suppression;
- expose `linenoisePreserveLine` for completion notices: retain the rendered
  input above the message, advance past wrapped rows (without an extra blank
  row at the exact margin), then redraw the same editable buffer below. This
  does not submit the command or add a history entry. Hide/Show for resize is
  unchanged;
- expose an optional length-aware history-navigation callback. PCE's standalone
  `CommandHistory` owns all submitted entries, duplicates and draft navigation;
  when the callback is installed the legacy internal list/temporary entry is
  not populated or modified. The shared recall rendering/folding path remains
  in linenoise, and explicit byte lengths prevent NUL-containing drafts from
  being truncated into executable prefixes.

Review and retain these patches and the PTY tests when updating the pin.
