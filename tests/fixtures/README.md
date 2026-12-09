# Test fixtures

`objects-response-sample.xml` — a hand-written but schema-accurate
`sbell user objects` response used by the offline parsers:

- 2 VMs: `Oracle` (running, 1 disk, 1 NIC) and `cal-market`
  (off, empty `<disk_list/>` and `<net_adaptor_list/>` edge case)
- a full `<sball-config>` node block for `ClusterCommand::parseConfig`

Run the smoke test against it:

```sh
cmake -S . -B build && cmake --build build
./build/parse-smoke tests/fixtures/objects-response-sample.xml
```

Expected: exit code 0 and `OK: parsed 2 VM(s), 1 started.` at the end.
