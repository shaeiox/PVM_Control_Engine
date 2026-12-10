#!/usr/bin/env python3
"""Small local overhead sample, not a performance guarantee. No sbell needed."""
import os
from pathlib import Path
import statistics
import subprocess
import sys
import tempfile
import time

driver = str(Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory(prefix='pce-benchmark-') as temp:
    root = Path(temp)
    logs = root / 'logs'
    logs.mkdir(mode=0o2770)
    config = root / 'config'
    config.write_text(f'logging.directory={logs}\n')
    samples = {'off': [], 'info': [], 'debug': []}
    for i in range(110):
        # Interleave modes to reduce warmup/load bias; discard initial samples.
        for mode, flags in [('off', ['--no-log']), ('info', []), ('debug', ['--debug'])]:
            start = time.perf_counter_ns()
            p = subprocess.run([driver, str(config), 'pce', *flags, 'version'],
                               stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
            elapsed = (time.perf_counter_ns() - start) / 1e6
            if p.returncode or p.stderr:
                raise SystemExit(f'Benchmark failed: {p.stderr!r}')
            if i >= 10: samples[mode].append(elapsed)
    print('100 runs/mode; local version command including OS process startup (milliseconds)')
    for mode, values in samples.items():
        print(f'{mode:5s} median={statistics.median(values):.3f} p95={sorted(values)[94]:.3f}')
