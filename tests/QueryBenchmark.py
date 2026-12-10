#!/usr/bin/env python3
"""Synthetic scheduling benchmark using the same fake sbell as the tests."""
import statistics
import time
from QueryConcurrency import QueryTests

case = QueryTests()
case.setUp()
try:
    expected = None
    print('Synthetic fake sbell only; six deliberately staggered query delays.')
    print('Five runs per limit, DEBUG enabled; no live backend.')
    for limit in (1, 3, 6):
        samples = []
        batches = []
        for _ in range(5):
            start = time.perf_counter()
            p = case.run_cli('--query-concurrency', str(limit), '--debug', 'vdis')
            elapsed = (time.perf_counter() - start) * 1000
            if p.returncode or p.stderr:
                raise RuntimeError(p.stderr)
            if expected is None: expected = p.stdout
            if p.stdout != expected: raise RuntimeError('Output changed with concurrency')
            samples.append(elapsed)
            batches.append([r['duration_ms'] for r in case.log_rows()
                            if r['event'] == 'inventory.query_batch.finished'][-1])
        print(f'limit={limit} wall_median_ms={statistics.median(samples):.3f} '
              f'batch_median_ms={statistics.median(batches):.3f}')
finally:
    case.tearDown()
