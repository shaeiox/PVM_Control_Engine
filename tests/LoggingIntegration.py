#!/usr/bin/env python3
"""Offline integration tests: temporary HOME/config/logs, fake sbell, no real VMs."""
import concurrent.futures
import fcntl
import json
import os
from pathlib import Path
import stat
import subprocess
import sys
import tempfile
import time
import unittest

DRIVER = str(Path(sys.argv.pop(1)).resolve())

class LoggingTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='pce-log-test-')
        self.root = Path(self.temp.name)
        self.logs = self.root / 'logs'
        self.logs.mkdir(mode=0o2770)
        self.config = self.root / 'config'
        self.write_config()
        (self.root / '.config/pce').mkdir(parents=True)
        (self.root / '.config/pce/token').write_text('TOKEN_MUST_NOT_LEAK')
        bin_dir = self.root / 'bin'
        bin_dir.mkdir()
        fake = bin_dir / 'sbell'
        fake.write_text('''#!/usr/bin/env python3
import os, sys, time
mode = os.environ.get('FAKE_MODE', 'ok')
if mode == 'slow': time.sleep(0.04)
if sys.argv[2] == 'login' and mode == 'ok':
    print('<response><status>success</status><description>TOKEN_MUST_NOT_LEAK</description></response>')
    sys.exit(0)
if mode == 'exit':
    print('<status>success</status> SECRET_RESPONSE')
    sys.exit(7)
if mode == 'signal':
    import signal
    os.kill(os.getpid(), signal.SIGTERM)
if mode == 'empty': sys.exit(0)
if mode == 'unauthorized':
    print('<status>error</status><what>UnAuthorized</what> SECRET_RESPONSE')
    sys.exit(0)
if mode == 'error' or (mode == 'stop-error' and sys.argv[2] == 'stop'):
    print('<status>error</status><description>SECRET_RESPONSE</description>')
    sys.exit(0)
if mode == 'optional' and 'pvm_desktop_app_virtual_desktop' in sys.argv[3]:
    print('<status>error</status><description>SECRET_RESPONSE</description>')
    sys.exit(0)
print('<response><status>success</status>')
if sys.argv[2] == 'objects' and 'pvm_vmm_virtual_machine' in sys.argv[3]:
    print('<pvm_vmm_obj><uuid>11111111-1111-1111-1111-111111111111</uuid><name>test-vm</name><local_status>started</local_status><description>SECRET_RESPONSE</description></pvm_vmm_obj>')
print('</response>')
''')
        fake.chmod(0o755)
        self.env = dict(os.environ, HOME=str(self.root), PATH=f'{bin_dir}:/usr/bin:/bin')

    def tearDown(self):
        self.temp.cleanup()

    def write_config(self, **updates):
        values = dict(enabled='true', directory=str(self.logs), level='info', max_bytes='10485760', archives='5')
        values.update(updates)
        self.config.write_text(''.join(f'logging.{k}={v}\n' for k, v in values.items()))
        self.config.chmod(0o644)

    def run_cli(self, *args, mode='ok', input=None):
        return subprocess.run([DRIVER, str(self.config), 'pce', *args], env=dict(self.env, FAKE_MODE=mode),
                              input=input, text=True, capture_output=True, timeout=10)

    def records(self):
        files = list(self.logs.glob('pce.log*'))
        return [json.loads(line) for f in files for line in f.read_text().splitlines()]

    def test_info_success_identity_and_secrets(self):
        p = self.run_cli('vm', 'stop', '1', '--yes')
        self.assertEqual(p.returncode, 0, p.stderr)
        self.assertIn('request succeeded', p.stdout)
        rows = self.records()
        self.assertEqual(len({r['run_id'] for r in rows}), 1)
        self.assertTrue(all(r['timestamp'].endswith('Z') for r in rows))
        self.assertTrue(all(r['uid'] == os.getuid() for r in rows))
        action = next(r for r in rows if r['event'] == 'action.finished')
        self.assertEqual(action['outcome'], 'request_succeeded')
        self.assertFalse(action['state_verified'])
        start = next(r for r in rows if r['event'] == 'action.started')
        self.assertEqual(start['target_uuid'], '11111111-1111-1111-1111-111111111111')
        self.assertNotIn('TOKEN_MUST_NOT_LEAK', json.dumps(rows))
        self.assertNotIn('SECRET_RESPONSE', json.dumps(rows))
        self.assertNotIn('inventory.parse.finished', [r['event'] for r in rows])
        self.assertEqual(stat.S_IMODE((self.logs / 'pce.log').stat().st_mode), 0o660)
        self.assertEqual(stat.S_IMODE((self.logs / '.pce.lock').stat().st_mode), 0o660)

    def test_login_does_not_log_password_or_token(self):
        p = self.run_cli('login', 'test-account', input='PASSWORD_MUST_NOT_LEAK\n')
        self.assertEqual(p.returncode, 0, p.stderr)
        rows = self.records()
        self.assertIn('auth.login.finished', [r['event'] for r in rows])
        self.assertNotIn('PASSWORD_MUST_NOT_LEAK', json.dumps(rows))
        self.assertNotIn('TOKEN_MUST_NOT_LEAK', json.dumps(rows))

    def test_write_failure_does_not_fail_command(self):
        import resource
        import signal
        def limit_file_size():
            signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
            resource.setrlimit(resource.RLIMIT_FSIZE, (0, 0))
        p = subprocess.run([DRIVER, str(self.config), 'pce', 'version'],
                           text=True, capture_output=True, timeout=10, preexec_fn=limit_file_size)
        self.assertEqual(p.returncode, 0, p.stderr)
        self.assertEqual(p.stderr.count('Warning:'), 1)
        self.assertEqual(p.stdout.strip(), 'pce 1.0.0')

    def test_level_shortcut_persistence_filtering_and_validation(self):
        p = self.run_cli('logs', 'level', 'debug')
        self.assertEqual(p.returncode, 0, p.stderr)
        self.assertIn('logging.level=debug', self.config.read_text())
        self.assertIn('logging.enabled=true', self.config.read_text())
        self.assertEqual(self.run_cli('vms').returncode, 0) # old CLI syntax still works
        rows = self.records()
        run = rows[-1]['run_id']
        self.assertIn('inventory.parse.finished', [r['event'] for r in rows if r['run_id'] == run])
        self.assertEqual(self.run_cli('logs', 'level', 'info').returncode, 0)
        self.assertEqual(self.run_cli('vms').returncode, 0)
        rows = self.records(); run = rows[-1]['run_id']
        self.assertNotIn('DEBUG', [r['level'] for r in rows if r['run_id'] == run])
        saved = self.config.read_bytes()
        for args in [('logs', 'level'), ('logs', 'level', 'trace'), ('logs', 'level', 'debug', 'extra')]:
            self.assertNotEqual(self.run_cli(*args).returncode, 0)
            self.assertEqual(self.config.read_bytes(), saved)
        self.assertEqual(self.run_cli('logs', 'disable').returncode, 0)
        self.assertEqual(self.run_cli('logs', 'level', 'debug').returncode, 0)
        self.assertIn('logging.enabled=false', self.config.read_text())
        self.assertIn('logging.level=debug', self.run_cli('logs', 'status').stdout)
        self.assertEqual(self.run_cli('config', 'set', 'logging.level', 'info').returncode, 0)
        self.assertIn('logging.level=info', self.config.read_text())

    def test_debug_stages_and_timings(self):
        p = self.run_cli('--debug', 'vm', 'stop', '1', '--yes', mode='slow')
        self.assertEqual(p.returncode, 0, p.stderr)
        rows = self.records()
        parse = next(r for r in rows if r['event'] == 'inventory.parse.finished')
        self.assertEqual(parse['record_count'], 1)
        self.assertGreaterEqual(parse['duration_ms'], 0)
        self.assertGreater(parse['parent_span_id'], 0)
        calls = [r for r in rows if r['event'] == 'process.sbell.finished']
        self.assertEqual(len(calls), 2)
        self.assertTrue(all(r['duration_ms'] >= 35 for r in calls))
        self.assertIn('target.resolve.finished', [r['event'] for r in rows])

    def test_cancel_and_confirmation_wait(self):
        p = self.run_cli('vm', 'stop', '1', input='n\n')
        self.assertEqual(p.returncode, 1)
        rows = self.records()
        for event in ['command.finished', 'action.finished', 'confirmation.wait.finished']:
            self.assertEqual(next(r for r in rows if r['event'] == event)['outcome'], 'cancelled')
        self.assertEqual(len([r for r in rows if r['event'] == 'process.sbell.started']), 1)

    def test_required_backend_failures_exit_nonzero_and_redacted(self):
        for mode in ['error', 'exit', 'empty', 'unauthorized', 'signal', 'stop-error']:
            with self.subTest(mode=mode):
                p = self.run_cli('vm', 'stop', '1', '--yes', mode=mode)
                self.assertEqual(p.returncode, 1)
                rows = self.records()
                self.assertEqual(rows[-1]['outcome'], 'failed')
                self.assertNotIn('SECRET_RESPONSE', json.dumps(rows))
                self.assertNotIn('TOKEN_MUST_NOT_LEAK', json.dumps(rows))

    def test_vm_power_catalog_dispatch_and_confirmation(self):
        for action in ['start', 'stop', 'pause', 'resume', 'reset', 'kill']:
            p = self.run_cli('vm', action, '1', '--yes')
            self.assertEqual(p.returncode, 0, (action, p.stderr))
            requests = [r for r in self.records() if r['event'] == 'sbell.request.started']
            self.assertEqual([r['operation'] for r in requests[-2:]], ['objects', action])
            before = len(requests)
            p = self.run_cli('vm', action, '1', input='n\n')
            self.assertEqual(p.returncode, 1, (action, p.stderr))
            requests = [r for r in self.records() if r['event'] == 'sbell.request.started']
            self.assertEqual(len(requests), before + 1)
            self.assertEqual(requests[-1]['operation'], 'objects')

    def test_optional_query_warns_without_failing_command(self):
        p = self.run_cli('--debug', 'vdis', mode='optional')
        self.assertEqual(p.returncode, 0, p.stderr)
        rows = self.records()
        self.assertIn('inventory.family_skipped', [r['event'] for r in rows])
        self.assertEqual(rows[-1]['outcome'], 'success')

    def test_no_log_and_persistent_disable_enable(self):
        p = self.run_cli('--no-log', 'version')
        self.assertEqual(p.returncode, 0)
        self.assertFalse(list(self.logs.iterdir()))
        self.assertEqual(self.run_cli('logs', 'disable').returncode, 0)
        before = (self.logs / 'pce.log').read_bytes()
        self.assertEqual(self.run_cli('--debug', 'version').returncode, 0)
        self.assertEqual((self.logs / 'pce.log').read_bytes(), before)
        self.assertEqual(self.run_cli('logs', 'enable').returncode, 0)
        self.assertEqual(self.run_cli('version').returncode, 0)
        self.assertGreater((self.logs / 'pce.log').stat().st_size, len(before))

    def test_config_path_validation_and_preservation(self):
        before = self.config.read_bytes()
        for key, value in [('directory', 'relative'), ('directory', str(self.root / 'missing')),
                           ('max_bytes', '1'), ('archives', '-1'), ('archives', '21'),
                           ('level', 'trace'), ('enabled', 'yes'), ('unknown', 'x')]:
            self.assertEqual(self.run_cli('config', 'set', f'logging.{key}', value).returncode, 1)
            self.assertEqual(self.config.read_bytes(), before)
        new = self.root / 'other-logs'
        new.mkdir(mode=0o2770)
        self.assertEqual(self.run_cli('config', 'set', 'logging.directory', str(new)).returncode, 0)
        old_size = (self.logs / 'pce.log').stat().st_size
        self.assertEqual(self.run_cli('version').returncode, 0)
        self.assertTrue((new / 'pce.log').exists())
        self.assertEqual((self.logs / 'pce.log').stat().st_size, old_size)

    def test_rotation_concurrency_size_and_json(self):
        self.write_config(max_bytes='16384', archives='2')
        def emit(_):
            return subprocess.run([DRIVER, str(self.config), 'emit-test-records'], env=self.env,
                                  capture_output=True, timeout=20)
        with concurrent.futures.ThreadPoolExecutor(max_workers=5) as pool:
            results = list(pool.map(emit, range(5)))
        self.assertTrue(all(r.returncode == 0 for r in results))
        self.assertTrue(all(not r.stderr for r in results), [r.stderr for r in results])
        files = list(self.logs.glob('pce.log*'))
        self.assertEqual(len(files), 3)
        self.assertTrue(all(f.stat().st_size <= 16384 for f in files))
        rows = self.records()
        self.assertTrue(rows)
        self.assertTrue(all(r['escaped'] == 'quote"\n\t\\' for r in rows))
        # Lowering archive count enforces the new budget on the next write.
        self.write_config(max_bytes='16384', archives='0')
        self.run_cli('version')
        self.assertEqual(len(list(self.logs.glob('pce.log*'))), 1)

    def test_large_records_bounded_valid_json(self):
        p = subprocess.run([DRIVER, str(self.config), 'emit-large-record'], capture_output=True, timeout=10)
        self.assertEqual(p.returncode, 0)
        self.assertLessEqual((self.logs / 'pce.log').stat().st_size, 8192)
        self.assertTrue(self.records()[0]['record_truncated'])

    def test_unavailable_directory_warns_once_but_command_works(self):
        self.write_config(directory=str(self.root / 'missing'))
        p = self.run_cli('version')
        self.assertEqual(p.returncode, 0)
        self.assertEqual(p.stderr.count('Warning:'), 1)
        self.assertEqual(p.stdout.strip(), 'pce 1.0.0')

    def test_invalid_configuration_fails_open_without_leaking(self):
        self.config.write_text('logging.level=SECRET_RESPONSE\n')
        p = self.run_cli('version')
        self.assertEqual(p.returncode, 0)
        self.assertEqual(p.stderr.count('Warning:'), 1)
        self.assertNotIn('SECRET_RESPONSE', p.stderr)
        self.assertFalse(list(self.logs.iterdir()))
        self.assertEqual(self.run_cli('config', 'show').returncode, 1)

    def test_symlink_and_hardlink_refused(self):
        victim = self.root / 'victim'
        victim.write_text('DO NOT MODIFY')
        path = self.logs / 'pce.log'
        path.symlink_to(victim)
        p = self.run_cli('version')
        self.assertEqual(p.returncode, 0)
        self.assertIn('Warning:', p.stderr)
        self.assertEqual(victim.read_text(), 'DO NOT MODIFY')
        path.unlink()
        os.link(victim, path)
        self.assertIn('Warning:', self.run_cli('version').stderr)
        self.assertEqual(victim.read_text(), 'DO NOT MODIFY')

    def test_partial_record_recovery(self):
        self.run_cli('version')
        with (self.logs / 'pce.log').open('ab') as f:
            f.write(b'{"interrupted":')
        p = self.run_cli('version')
        self.assertEqual(p.returncode, 0, p.stderr)
        self.assertEqual(len(self.records()), 4)

    def test_busy_lock_is_bounded_and_warns_once(self):
        self.run_cli('version')
        with (self.logs / '.pce.lock').open('a') as lock:
            fcntl.flock(lock, fcntl.LOCK_EX)
            start = time.monotonic()
            p = self.run_cli('version')
            elapsed = time.monotonic() - start
        self.assertEqual(p.returncode, 0)
        self.assertEqual(p.stderr.count('Warning:'), 1)
        self.assertLess(elapsed, 1)

    def test_stdout_stable_and_unknown_args_not_logged(self):
        a = self.run_cli('vms')
        b = self.run_cli('--no-log', 'vms')
        self.assertEqual(a.stdout, b.stdout)
        self.assertEqual(self.run_cli('SECRET_RESPONSE').returncode, 2)
        self.assertNotIn('SECRET_RESPONSE', json.dumps(self.records()))

    def test_config_and_status_require_no_token(self):
        (self.root / '.config/pce/token').unlink()
        self.assertEqual(self.run_cli('config', 'show').returncode, 0)
        p = self.run_cli('logs', 'status')
        self.assertEqual(p.returncode, 0, p.stderr)
        self.assertIn('managed_bytes=', p.stdout)

if __name__ == '__main__':
    unittest.main()
