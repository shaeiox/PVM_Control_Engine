#!/usr/bin/env python3
"""Optional root/non-root interoperability test; sudo -n is required.
Only touches a newly created temporary directory. Does not create users/groups.
Run as a regular user: python3 tests/LoggingPrivileges.py build/logging-test-driver
"""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

if os.geteuid() == 0:
    raise SystemExit('Run this test as an ordinary user with sudo -n access')
subprocess.run(['sudo', '-n', 'true'], check=True)
driver = str(Path(sys.argv[1]).resolve())
with tempfile.TemporaryDirectory(prefix='pce-privileges-') as temp:
    root = Path(temp)
    logs = root / 'logs'
    logs.mkdir()
    config = root / 'config'
    config.write_text(f'logging.directory={logs}\nlogging.max_bytes=16384\nlogging.archives=2\n')
    try:
        # Dedicated group is represented by the test user's primary group.
        subprocess.run(['sudo', '-n', 'chown', f'root:{os.getgid()}', str(root), str(logs)], check=True)
        subprocess.run(['sudo', '-n', 'chmod', '2770', str(logs)], check=True)
        subprocess.run(['sudo', '-n', 'chmod', '0755', str(root)], check=True)
        subprocess.run(['sudo', '-n', 'chown', 'root:root', str(config)], check=True)
        config_args = [driver, str(config), 'pce']
        # root creates files; non-root appends and rotates them; root resumes.
        for prefix in [['sudo', '-n'], [], ['sudo', '-n']]:
            p = subprocess.run(prefix + [driver, str(config), 'emit-test-records'], capture_output=True, text=True)
            assert p.returncode == 0 and not p.stderr, (p.returncode, p.stderr)
        original = config.read_bytes()
        p = subprocess.run(config_args + ['logs', 'level', 'debug'], capture_output=True, text=True)
        assert p.returncode == 1 and 'requires root' in p.stderr, p
        assert config.read_bytes() == original
        p = subprocess.run(['sudo', '-n'] + config_args + ['logs', 'level', 'debug'], capture_output=True, text=True)
        assert p.returncode == 0 and 'logging.level=debug' in config.read_text(), p.stderr
        p = subprocess.run(config_args + ['logs', 'disable'], capture_output=True, text=True)
        assert p.returncode == 1 and 'requires root' in p.stderr, p
        p = subprocess.run(['sudo', '-n'] + config_args + ['logs', 'disable'], capture_output=True, text=True)
        assert p.returncode == 0, p.stderr
        before = {f.name: f.read_bytes() for f in logs.glob('pce.log*')}
        p = subprocess.run(config_args + ['version'], capture_output=True, text=True)
        assert p.returncode == 0 and not p.stderr, p.stderr
        assert before == {f.name: f.read_bytes() for f in logs.glob('pce.log*')}
        records = [json.loads(line) for content in before.values() for line in content.splitlines()]
        assert records and all(r['euid'] in (0, os.geteuid()) for r in records)
        assert sum(len(v) for v in before.values()) <= 3 * 16384
        print('PASS: root/non-root append + rotation, root-only configuration, shared disable')
    finally:
        # Restore ownership for TemporaryDirectory's cleanup, never system paths.
        subprocess.run(['sudo', '-n', 'chown', '-R', f'{os.getuid()}:{os.getgid()}', temp], check=True)
