# Bounded concurrent inventory queries

## What changed

Previously `vdis` ran five Desktop-family queries followed by one Template query,
waiting for each child process before starting the next. It now schedules all
six **read-only `sbell user objects` queries** with at most **3 active children
per CLI invocation**. A free slot is refilled as soon as a child exits and its
output is collected; there is no fixed-size wave barrier.

`vdi template` also uses the combined scheduling batch for its Template records
and best-effort Desktop counts. Other Desktop consumers use the same bounded
scheduler for the five families they already needed. A lone Template lookup is
still one query; no unused families are fetched for it.

This is **not** a combined server query: the existing per-type query expressions
are unchanged. The repository contains no sbell protocol documentation or live
endpoint proving support for multi-type XPath expressions. We do not silently
assume OR/union support or change server filtering semantics. Query consolidation
remains a future option once the backend contract has been verified.

## Use and fallback

```bash
# Default: up to three concurrent inventory queries.
pce --debug vdis

# Compatibility fallback for sbell deployments that serialize/reject sessions.
pce --query-concurrency 1 --debug vdis

# Explicit lower/higher bound for a measured comparison (allowed: 1..6).
pce --query-concurrency 2 vdis
pce --query-concurrency 6 --debug vdis
```

The option is a global **prefix** option (before the command) and only affects
inventory scheduling. It is per-invocation, not a persistent setting in the
logging configuration, and does not require root. Multiple independent CLI
invocations each get their own limit, not a host-wide shared quota.

No live sbell server was exercised during development. Verify that your deployed
version supports overlapping read queries with the same token. Start with 1 vs
3 and compare output/errors as well as latency; if the backend rejects overlapping
requests, use 1. There is **no automatic retry/fallback**, which could hide errors
or amplify server load. Default concurrency is a client scheduling choice, not
a claim that the server itself processes requests in parallel.

## What is deliberately unchanged

- Family order and record order within each response determine row numbers.
  Completion order never changes the list or target selected by a row number.
- The first Desktop family remains mandatory; other family's application-level
  XML failures can be skipped with a warning, as before. `vdis` tolerates a failed
  Template query and displays the UUID instead of the Template name.
- Template listings require their Template query; Desktop counts are best-effort.
- Process errors, empty responses and unauthorized sessions remain fatal, even
  on an otherwise optional query. Fatal results stop new launches, terminate
  currently running query process groups and reap direct children.
- Already launched read-only queries can run even if a different family later
  fails. Application-level response failures are collected in input order;
  they do not retry or change server state.
- VM power operations are **never batched or parallelized**. An action's inventory
  fetch may be concurrent, but it finishes before target resolution, confirmation
  and the single existing `vm stop/start/...` request. No action is retried.

## Implementation and safety

`Process::runBatch` uses `posix_spawnp` and nonblocking read ends monitored by
`poll`. Both stdout and stderr are drained from each child, including responses
larger than pipe capacity; waiting for one child's exit must not block another
child on a full pipe. Writes in the child remain blocking. A bounded read slice
per visit prevents a verbose response from starving the other pipes.

There are **no worker threads**. The logger and parser remain single-threaded;
response parsing happens after collection, in deterministic family order.
`Process::run` shares the same spawn/drain implementation with a concurrency of
one, preserving single-call behavior for authentication and actions.

Each child gets a separate process group for exception cleanup. Pipe and logger
fds use close-on-exec. In a batch failure the active groups are killed and direct
children waited for; no query is intentionally left running in the background.
SIGINT (Ctrl-C), SIGTERM and SIGHUP during process execution are handled by setting a
signal-safe flag; the parent then cancels/reaps its children, records a cancelled
command and exits with 128 + signal (130/143/129). No I/O or logging runs inside the
signal handler. SIGKILL cannot be handled, and children that deliberately escape
their process group are outside this cleanup guarantee. No backend timeout or output
size cap has been added in this change. A hung query can still prevent command
completion. Peak response memory can grow because several XML responses are
retained before parsing; the six-query limit bounds process count, not payload
size. Use concurrency 1 if the deployed backend cannot tolerate overlap.

## Interpreting logs

- `inventory.query_batch.started/finished`: query count, configured concurrency
  limit, batch wall time and number of unsuccessful response payloads.
- `sbell.request.started/finished`: family type, stable query index, request
  result and elapsed time at INFO.
- `inventory.fetch` (DEBUG): the same family fetch boundary.
- `process.sbell`: process result and byte count under its request span.
- `inventory.parse` (DEBUG): family type, record count and parsing time.

Per-request spans start **when the process slot opens**, not when the request is
queued. Explicit detached parent IDs let sibling spans overlap and finish in
any order without corrupting the logger's synchronous context stack. Completion
is observed after output drain and child reaping; `poll` uses a short timer when
stdout closes before process exit, so timings are client-observed, not exact
kernel execution times.

Do **not** add concurrent request durations to estimate total time. For example,
three simultaneous 280 ms requests can each report about 280 ms while the batch
wall time is around 280 ms, not 840 ms. For six similar requests and limit 3,
roughly two rounds may suffice **if** the backend supports real overlap; there
is no guarantee for actual backend throughput or latency.

## Verification

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
python3 tests/QueryBenchmark.py build/logging-test-driver
```

Tests use a fake sbell, temporary tokens/config/log directories, controlled
out-of-order responses and a separate start/finish trace. Coverage includes
limits 1/3/6, unchanged output and row numbering, parent span correctness,
large stdout/stderr, authorization/process/optional failures, stopping queued
work, reaping children on failure/SIGINT/SIGTERM, and exactly one power action after discovery completes.
The benchmark is synthetic and must not be presented as a production speedup.

Family requirements now live explicitly in `VdiQuery::desktopFamilies()`, not
in a positional `i == 0` condition. For malformed-response boundaries, the
required/optional table and offline regression coverage, see [reliability.md](reliability.md).
