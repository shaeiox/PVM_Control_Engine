# Inventory boundaries and token persistence

These are targeted safeguards, not a backend abstraction or a new entity model.
No live backend is needed for their tests.

## Inventory responses

`InventoryXml` is a boundary check for the existing sbell tag-only format used by
`ObjectsQuery::parseVms` and `VdiQuery::parseDesktops`. It checks balanced tags,
a single response-level `success`/`error` status, complete object blocks, and
unique direct-child UUID/name fields before records are published. UUIDs use
the existing identifier resolver's lexical check (with a length bound), not a
new UUID-version policy. Missing/blank names or invalid identities fail the
whole parse, rather than leaving a partially populated completion snapshot.
Nested names/UUIDs cannot replace the object's own identity.

A success response containing no records is still a valid empty inventory.
Missing or nonnumeric optional capacity/usage fields retain the old conversion
behavior. Comments, single CDATA scalar values, XML declarations and self-closing
detail tags are supported. Bare status-led response fragments are retained for
compatibility with sbell error responses. Plain diagnostic text after a closed
response is tolerated because the current transport combines stdout and stderr;
a second XML root or dangling tag is not.

This is **not a general XML parser or a complete XML-standard validator**:
attributes, namespaces, DTDs and processing instructions other than an initial
XML declaration are unsupported and fail explicitly. Entity decoding/expansion
has not been added. Nesting is capped at 128. Unknown `pvm_*_obj` schemas fail
instead of silently appearing as an empty list. Existing detail formatters still
use raw XML and the existing `Xml` helpers; this change does not replace them.
A deployment with a different response schema needs an actual captured fixture
and a deliberate parser change, not a guessed fallback.

Malformed structure/identity throws `InventoryParseError` (a `BackendFailure`),
including for optional families. It is not session expiry, does not discard the
local token, and cannot trigger a power operation from partial results. Diagnostic
wording is in the central `Error` catalog; payloads are not added to logs.

## Explicit family policy

`VdiQuery::desktopFamilies()` owns type and requirement together:

| Family | Application-level error policy |
| --- | --- |
| Desktop (`pvm_desktop_virtual_desktop`) | Required: fail desktop inventory |
| Lite, App, Clone, Link | Optional: skip with warning |

This preserves the historical **Desktop**, not Lite, requirement. Array order
only determines row numbering; a reordering test verifies that moving the
required family does not change its policy. `desktopTypes()` derives its query
list from this table. Transport and authentication failures remain fatal before
merging. Optional application-level failures set `DesktopList::complete=false`
and mark merge logging as partial failure; existing best-effort CLI tables and
completion behavior are retained. The separate Template result keeps its
existing consumer-dependent use (required for a template command, best-effort
names for a desktop table).

## Token save contract (Linux)

`TokenStore::save` writes a new, exclusive 0600 staging file in the private 0700
`$HOME/.config/pce` directory, handles short writes/EINTR, checks permissions,
flushes and closes it, then atomically renames it over `token`. Directory-relative
file descriptors and no-follow/exclusive flags prevent symlink substitution from
redirecting a write or cleanup. A pre-existing token symlink or hard link is
replaced, never truncated through its target.

- HOME is the configured trust anchor. HOME and `.config` must be owned by the
  effective uid and not group/other-writable. The final HOME component, `.config`
  and `pce` cannot be directory symlinks. `pce` must be owned by that uid and is
  tightened to 0700. Root and manage should each use their own HOME; no ownership
  transfer or shared token is attempted.
- Before rename, any handled failure leaves the previous token intact and removes
  the staging file. Readers see the entire old or new token, not a truncated file.
- Newly created directory entries and the final rename are directory-synced.
  If the final directory sync fails **after rename**, the error explicitly says
  the token was replaced but crash durability is uncertain. There is no unsafe
  rollback attempt that could overwrite another successful login.
- An uncatchable kill can leave a private `.token-*` staging file. Such files are
  never reused or followed; there is no claim of cleanup after SIGKILL. A crash
  after rename has the usual filesystem/fsync guarantees, not a transactional
  rollback guarantee. Concurrent successful saves are last-rename-wins.
- `load`, `clear`, and the public TokenStore API are otherwise unchanged.

## Offline verification

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
# Optional: exercise the same temporary-directory token tests as root.
sudo build/token-store-unit
```

- `inventory-unit`: malformed/truncated/mismatched responses, nested identities,
  valid empty results, optional numeric fields, no partial cache publication,
  policy reordering and deterministic row numbering.
- `catalog-unit`: unique catalog paths, registered backend handler construction,
  aliases, section translation, target family and power-action metadata parity.
- `token-store-unit`: Linux linker-only syscall fault injection (no production
  test hooks), short writes/EINTR, permission/write/sync/close/rename failures,
  post-rename sync semantics, symlinks/hard links, SIGKILL before commit and
  concurrent readers. It runs only against a fresh temporary HOME.
- Existing fake-sbell integration tests additionally cover malformed optional
  inventory blocking actions, valid empty inventory, all six actions across
  VM/Desktop/Template dispatch, and VM confirmation cancellation. No real VM or
  backend is accessed.
