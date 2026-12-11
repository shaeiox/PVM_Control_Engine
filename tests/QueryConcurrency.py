#!/usr/bin/env python3
"""Bounded read-only scheduling tests using fake sbell; no live backend."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import unittest

DRIVER = str(Path(sys.argv.pop(1)).resolve())
TYPES = [
    'pvm_desktop_virtual_desktop', 'pvm_desktop_lite_virtual_desktop',
    'pvm_desktop_app_virtual_desktop', 'pvm_desktop_clone_virtual_desktop',
    'pvm_desktop_link_virtual_desktop', 'pvm_desktop_template',
]
FAKE = r'''#!/usr/bin/python3
import fcntl, json, os, re, signal, sys, time
from pathlib import Path
TYPES = ['pvm_desktop_virtual_desktop', 'pvm_desktop_lite_virtual_desktop',
'pvm_desktop_app_virtual_desktop', 'pvm_desktop_clone_virtual_desktop',
'pvm_desktop_link_virtual_desktop', 'pvm_desktop_template']
params = sys.argv[3]
mode = os.environ.get('MODE', 'normal')
trace = os.environ['TRACE']
def event(kind, **fields):
    with open(trace, 'a') as f:
        fcntl.flock(f, fcntl.LOCK_EX)
        f.write(json.dumps(dict(kind=kind, pid=os.getpid(), ns=time.monotonic_ns(), **fields)) + '\n')
        f.flush()
if sys.argv[1] == 'vm':
    event('action', operation=sys.argv[2], key=re.search(r'<vm_key>(.*?)</vm_key>', params).group(1))
    print('<response><status>success</status></response>')
    sys.exit(0)
i = next(i for i,t in enumerate(TYPES) if t in params)
event('start', index=i)
if mode == 'wait':
    time.sleep(3)
elif mode == 'fatal':
    if i == 1:
        time.sleep(.08)
        print('<response><status>error</status><what>UnAuthorized</what>SECRET_PAYLOAD</response>')
        event('end', index=i)
        sys.exit(0)
    time.sleep(3)
elif mode == 'exit' and i == 1:
    event('end', index=i)
    sys.exit(7)
elif mode == 'signal' and i == 1:
    os.kill(os.getpid(), signal.SIGTERM)
elif mode == 'empty' and i == 1:
    event('end', index=i)
    sys.exit(0)
else:
    # Force out-of-order completion, not merely simultaneous launch.
    time.sleep([.18, .03, .10, .04, .02, .06][i] if mode == 'normal' else .01)
if mode == 'malformed' and i == 2:
    print('<response><status>success</status><pvm_desktop_obj><uuid>partial')
    event('end', index=i)
    sys.exit(0)
if mode == 'empty-inventory':
    print('<response><status>success</status></response>')
    event('end', index=i)
    sys.exit(0)
if (mode == 'optional' and i == 2) or (mode == 'template-error' and i == 5) or (mode == 'required' and i == 0):
    print('<response><status>error</status><description>SECRET_PAYLOAD</description></response>')
else:
    uuid = f'{i+1:08d}-1111-1111-1111-111111111111'
    desc = 'SECRET_PAYLOAD' * (16000 if mode == 'large' else 1)
    print('<response><status>success</status>')
    print(f'<pvm_desktop_obj><uuid>{uuid}</uuid><name>family-{i}</name><type>{TYPES[i]}</type><description>{desc}</description><template_uuid>00000006-1111-1111-1111-111111111111</template_uuid><virtual_machine><local_status>started</local_status></virtual_machine></pvm_desktop_obj>')
    print('</response>')
    if mode == 'large':
        sys.stdout.flush()
        sys.stderr.write('STDERR_SECRET' * 12000)
        sys.stderr.flush()
event('end', index=i)
'''

class QueryTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='pce-query-test-')
        self.root = Path(self.temp.name)
        self.logs = self.root / 'logs'
        self.logs.mkdir(mode=0o2770)
        self.config = self.root / 'config'
        self.config.write_text(f'logging.directory={self.logs}\n')
        self.bin = self.root / 'bin'
        self.bin.mkdir()
        fake = self.bin / 'sbell'
        fake.write_text(FAKE)
        fake.chmod(0o755)
        token = self.root / '.config/pce/token'
        token.parent.mkdir(parents=True)
        token.write_text('TOKEN_SECRET')
        self.trace = self.root / 'trace.jsonl'
        self.env = dict(os.environ, HOME=str(self.root), PATH=f'{self.bin}:/usr/bin:/bin', TRACE=str(self.trace))

    def tearDown(self):
        self.temp.cleanup()

    def run_cli(self, *args, mode='normal'):
        self.trace.unlink(missing_ok=True)
        return subprocess.run([DRIVER, str(self.config), 'pce', *args], env=dict(self.env, MODE=mode),
                              text=True, capture_output=True, timeout=10)

    def trace_rows(self):
        return [json.loads(line) for line in self.trace.read_text().splitlines()] if self.trace.exists() else []

    def log_rows(self):
        return [json.loads(line) for line in (self.logs / 'pce.log').read_text().splitlines()]

    def concurrency(self, rows):
        active, maximum = 0, 0
        for row in rows:
            if row['kind'] == 'start': active += 1
            elif row['kind'] == 'end': active -= 1
            maximum = max(maximum, active)
        return maximum

    def test_default_bounded_overlap_order_and_output(self):
        serial = self.run_cli('--query-concurrency', '1', 'vdis')
        self.assertEqual(serial.returncode, 0, serial.stderr)
        self.assertEqual(self.concurrency(self.trace_rows()), 1)
        parallel = self.run_cli('--debug', 'vdis')
        self.assertEqual(parallel.returncode, 0, parallel.stderr)
        rows = self.trace_rows()
        self.assertEqual(self.concurrency(rows), 3)
        self.assertEqual(len([r for r in rows if r['kind'] == 'start']), 6)
        completed = [r['index'] for r in rows if r['kind'] == 'end']
        self.assertNotEqual(completed, list(range(6)))
        self.assertEqual(parallel.stdout, serial.stdout)
        # All five desktops are still numbered in family order, not completion order.
        for i, line in enumerate([l for l in parallel.stdout.splitlines() if 'family-' in l]):
            self.assertEqual(int(line.split()[0]), i + 1)
            self.assertIn(f'family-{i}', line)

    def test_limit_six_and_no_log(self):
        p = self.run_cli('--query-concurrency', '6', '--no-log', 'vdis')
        self.assertEqual(p.returncode, 0, p.stderr)
        self.assertGreater(self.concurrency(self.trace_rows()), 3)
        self.assertFalse(list(self.logs.iterdir()))

    def test_invalid_limits_fail_before_backend(self):
        for value in ['0', '7', '-1', 'abc', '2.5', '100000000000']:
            p = self.run_cli('--query-concurrency', value, 'vdis')
            self.assertEqual(p.returncode, 2, (value, p.stderr))
            self.assertFalse(self.trace.exists())
        self.assertEqual(self.run_cli('--query-concurrency').returncode, 2)

    def test_detached_span_tree_completion_and_metadata(self):
        p = self.run_cli('--debug', 'vdis')
        self.assertEqual(p.returncode, 0, p.stderr)
        rows = self.log_rows()
        starts = {r['span_id']: r for r in rows if r['event'].endswith('.started')}
        finishes = {r['span_id']: r for r in rows if r['event'].endswith('.finished')}
        self.assertEqual(set(starts), set(finishes))
        self.assertEqual(len(starts) + len(finishes), len(rows))
        for span, start in starts.items():
            self.assertEqual(start['parent_span_id'], finishes[span]['parent_span_id'])
            parent = start['parent_span_id']
            if parent: self.assertIn(parent, starts)
        batches = [r for r in starts.values() if r['event'] == 'inventory.query_batch.started']
        self.assertEqual(len(batches), 1)
        self.assertEqual(batches[0]['query_count'], 6)
        self.assertEqual(batches[0]['concurrency_limit'], 3)
        requests = [r for r in starts.values() if r['event'] == 'sbell.request.started']
        self.assertEqual({r['family_type'] for r in requests}, set(TYPES))
        for request in requests:
            parent = starts[request['parent_span_id']]
            self.assertEqual(parent['event'], 'inventory.fetch.started')
            self.assertEqual(parent['parent_span_id'], batches[0]['span_id'])
        text = json.dumps(rows)
        for secret in ['SECRET_PAYLOAD', 'TOKEN_SECRET', 'STDERR_SECRET']:
            self.assertNotIn(secret, text)

    def test_optional_and_required_response_errors(self):
        optional = self.run_cli('vdis', mode='optional')
        self.assertEqual(optional.returncode, 0, optional.stderr)
        self.assertIn('inventory.family_skipped', [r['event'] for r in self.log_rows()])
        self.assertNotIn('family-2', optional.stdout)
        required = self.run_cli('vdis', mode='required')
        self.assertEqual(required.returncode, 1)
        template = self.run_cli('vdis', mode='template-error')
        self.assertEqual(template.returncode, 0, template.stderr)
        self.assertIn('inventory.template_names_unavailable', [r['event'] for r in self.log_rows()])
        self.assertEqual(self.run_cli('vdi', 'template', mode='template-error').returncode, 1)
        # Desktop counts remain best-effort in a template listing.
        self.assertEqual(self.run_cli('vdi', 'template', mode='required').returncode, 0)

    def test_fatal_auth_aborts_queue_and_reaps_running_children(self):
        start = time.monotonic()
        p = self.run_cli('--debug', 'vdis', mode='fatal')
        self.assertEqual(p.returncode, 1)
        self.assertLess(time.monotonic() - start, 2)
        self.assertIn('UnAuthorized', p.stderr)
        trace = self.trace_rows()
        self.assertTrue(all(r['index'] < 3 for r in trace))
        for row in trace:
            self.assertFalse(Path(f'/proc/{row["pid"]}').exists(), row)
        rows = self.log_rows()
        starts = [r['span_id'] for r in rows if r['event'].endswith('.started')]
        ends = [r['span_id'] for r in rows if r['event'].endswith('.finished')]
        self.assertCountEqual(starts, ends)
        self.assertIn('cancelled', [r.get('outcome') for r in rows])
        self.assertEqual(rows[-1]['outcome'], 'failed')

    def test_parent_interrupt_cleans_up_children(self):
        import signal
        for sig in [signal.SIGINT, signal.SIGTERM]:
            self.trace.unlink(missing_ok=True)
            p = subprocess.Popen([DRIVER, str(self.config), 'pce', '--debug', 'vdis'],
                                 env=dict(self.env, MODE='wait'), text=True,
                                 stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            try:
                deadline = time.monotonic() + 3
                while time.monotonic() < deadline:
                    if len(self.trace_rows()) >= 3: break
                    time.sleep(.01)
                else: self.fail('Children did not start')
                p.send_signal(sig)
                _, stderr = p.communicate(timeout=3)
                self.assertEqual(p.returncode, 128 + sig, stderr)
                for row in self.trace_rows():
                    self.assertFalse(Path(f'/proc/{row["pid"]}').exists())
                rows = self.log_rows()
                self.assertEqual(rows[-1]['outcome'], 'cancelled')
                self.assertEqual(rows[-1]['signal'], sig)
            finally:
                if p.poll() is None:
                    p.kill()
                    p.communicate()

    def test_process_errors_are_fatal_even_in_optional_query(self):
        for mode in ['exit', 'signal', 'empty']:
            p = self.run_cli('vdis', mode=mode)
            self.assertEqual(p.returncode, 1, (mode, p.stderr))
            for row in self.trace_rows():
                self.assertFalse(Path(f'/proc/{row["pid"]}').exists(), row)

    def test_large_stdout_stderr_do_not_deadlock(self):
        p = self.run_cli('--query-concurrency', '6', 'vdis', mode='large')
        self.assertEqual(p.returncode, 0, p.stderr)
        ends = [r for r in self.log_rows() if r['event'] == 'process.sbell.finished']
        self.assertEqual(len(ends), 6)
        self.assertTrue(all(r['response_bytes'] > 250000 for r in ends))
        self.assertNotIn('SECRET_PAYLOAD', json.dumps(self.log_rows()))
        self.assertNotIn('STDERR_SECRET', json.dumps(self.log_rows()))

    def test_power_action_is_single_and_after_queries(self):
        p = self.run_cli('vdi', 'stop', '4', '--yes')
        self.assertEqual(p.returncode, 0, p.stderr)
        rows = self.trace_rows()
        self.assertEqual(len([r for r in rows if r['kind'] == 'start']), 5)
        actions = [r for r in rows if r['kind'] == 'action']
        self.assertEqual(len(actions), 1)
        self.assertEqual(actions[0]['key'], '00000004-1111-1111-1111-111111111111')
        self.assertTrue(all(r['ns'] < actions[0]['ns'] for r in rows if r['kind'] == 'end'))

    def test_corrupt_optional_family_is_not_empty_or_actionable(self):
        for command in [('vdis',), ('vdi', 'stop', '1', '--yes'), ('vdi', 'template')]:
            p = self.run_cli(*command, mode='malformed')
            self.assertEqual(p.returncode, 1, p.stderr)
            self.assertIn('inventory XML', p.stderr)
            self.assertNotIn('Total:', p.stdout)
            self.assertFalse([r for r in self.trace_rows() if r['kind'] == 'action'])
            self.assertEqual((self.root / '.config/pce/token').read_text(), 'TOKEN_SECRET')

    def test_valid_empty_inventory_remains_success(self):
        for command in [('vdis',), ('vdi', 'template')]:
            p = self.run_cli(*command, mode='empty-inventory')
            self.assertEqual(p.returncode, 0, p.stderr)
            self.assertFalse([r for r in self.trace_rows() if r['kind'] == 'action'])

    def test_all_desktop_and_template_power_dispatch(self):
        for prefix, key in [(('vdi',), 1), (('vdi', 'template'), 6)]:
            for action in ['start', 'stop', 'pause', 'resume', 'reset', 'kill']:
                p = self.run_cli(*prefix, action, '1', '--yes', mode='quick')
                self.assertEqual(p.returncode, 0, (prefix, action, p.stderr))
                actions = [r for r in self.trace_rows() if r['kind'] == 'action']
                self.assertEqual(len(actions), 1)
                self.assertEqual(actions[0]['operation'], action)
                self.assertEqual(actions[0]['key'], f'{key:08d}-1111-1111-1111-111111111111')

    def test_missing_binary_fails_cleanly(self):
        (self.bin / 'sbell').unlink()
        p = self.run_cli('vdis')
        self.assertEqual(p.returncode, 1)
        self.assertIn('executable not found', p.stderr)
        rows = self.log_rows()
        self.assertEqual(rows[-1]['outcome'], 'failed')

if __name__ == '__main__':
    unittest.main()
