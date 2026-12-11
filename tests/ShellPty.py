#!/usr/bin/env python3
"""PTY tests with a fake sbell. No packages, live VMs, or real system config."""
import fcntl
import json
import os
from pathlib import Path
import pty
import re
import select
import signal
import struct
import subprocess
import sys
import tempfile
import termios
import time
import unittest

DRIVER = str(Path(sys.argv.pop(1)).resolve())
FAKE = r'''#!/usr/bin/python3
import json, os, sys, time
from pathlib import Path
mode=Path(os.environ['MODE']).read_text()
with open(os.environ['TRACE'],'a') as f:
    f.write(json.dumps({'module':sys.argv[1], 'operation':sys.argv[2]})+'\n')
if sys.argv[2]=='login':
    print('<response><status>success</status><description>NEW_TOKEN_SECRET</description></response>')
    sys.exit(0)
if mode=='slow': time.sleep(4)
if mode=='expired':
    print('<status>error</status><what>UnAuthorized</what>')
    sys.exit(0)
if mode=='error':
    print('<status>error</status><description>SECRET_XML</description>')
    sys.exit(0)
print('<response><status>success</status>')
if sys.argv[2]=='objects':
    if 'pvm_vmm_virtual_machine' in sys.argv[3] and mode!='empty':
        for i,name in enumerate(['Database Server','DB "Prod"','雪サーバー','Dup','Dup'],1):
            print(f'<pvm_vmm_obj><uuid>{i:08d}-1111-1111-1111-111111111111</uuid><name>{name}</name><local_status>started</local_status></pvm_vmm_obj>')
    elif 'pvm_desktop_lite_virtual_desktop' in sys.argv[3]:
        print('<pvm_desktop_obj><uuid>77777777-1111-1111-1111-111111111111</uuid><name>Desk One</name><type>pvm_desktop_lite_virtual_desktop</type></pvm_desktop_obj>')
    elif 'pvm_desktop_template' in sys.argv[3]:
        print('<pvm_desktop_obj><uuid>88888888-1111-1111-1111-111111111111</uuid><name>Template One</name><type>pvm_desktop_template</type></pvm_desktop_obj>')
print('</response>')
'''
ENABLE=b'\x1b[?2004h'

class Terminal:
    def __init__(self,args,env,columns=100):
        self.pid,self.fd=pty.fork()
        if self.pid==0:
            fcntl.ioctl(0,termios.TIOCSWINSZ,struct.pack('HHHH',24,columns,0,0))
            os.execve(DRIVER,args,env)
        self.buffer=b''
        self.all=b''
        self.status=None
        self.prompt()
    def send(self,s): os.write(self.fd,s.encode() if isinstance(s,str) else s)
    def expect(self,needle,timeout=5):
        if isinstance(needle,str): needle=needle.encode()
        deadline=time.monotonic()+timeout
        while needle not in self.buffer:
            remaining=deadline-time.monotonic()
            if remaining<=0: raise AssertionError(f'Missing {needle!r}; output={self.buffer[-3000:]!r}')
            if select.select([self.fd],[],[],remaining)[0]:
                try: data=os.read(self.fd,65536)
                except OSError: data=b''
                if not data: raise AssertionError(f'PTY ended before {needle!r}: {self.buffer[-3000:]!r}')
                self.buffer+=data; self.all+=data
        end=self.buffer.index(needle)+len(needle)
        data=self.buffer[:end]; self.buffer=self.buffer[end:]
        return data.decode('utf8','replace')
    def prompt(self,text='pce> '):
        a=self.expect(ENABLE)
        return a+self.expect(text)
    def command(self,line,prompt='pce> '):
        self.send(line+'\r')
        return self.prompt(prompt)
    def finish(self):
        _,status=os.waitpid(self.pid,0)
        self.status=os.waitstatus_to_exitcode(status)
        return self.status
    def close(self):
        if self.status is None:
            try: os.kill(self.pid,signal.SIGKILL)
            except ProcessLookupError: pass
            try: os.waitpid(self.pid,0)
            except ChildProcessError: pass
        os.close(self.fd)

class ShellTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(prefix='pce-shell-')
        self.root=Path(self.temp.name)
        logs=self.root/'logs'; logs.mkdir(mode=0o2770)
        self.config=self.root/'config'; self.config.write_text(f'logging.directory={logs}\n')
        self.trace=self.root/'trace'; self.mode=self.root/'mode'; self.mode.write_text('ok')
        bindir=self.root/'bin'; bindir.mkdir()
        fake=bindir/'sbell'; fake.write_text(FAKE); fake.chmod(0o755)
        self.token=self.root/'.config/pce/token'; self.token.parent.mkdir(parents=True); self.token.write_text('TOKEN_SECRET')
        self.env=dict(os.environ,HOME=str(self.root),PATH=f'{bindir}:/usr/bin:/bin',TERM='xterm-256color',TRACE=str(self.trace),MODE=str(self.mode))
        self.t=None
    def tearDown(self):
        if self.t: self.t.close()
        self.temp.cleanup()
    def start(self,implicit=False):
        self.t=Terminal([DRIVER,str(self.config),'pce']+([] if implicit else ['shell']),self.env)
        return self.t
    def calls(self):
        return [json.loads(x) for x in self.trace.read_text().splitlines()] if self.trace.exists() else []
    def records(self):
        return [json.loads(x) for x in (self.root/'logs/pce.log').read_text().splitlines()]
    def test_non_tty_and_existing_cli(self):
        for args in [[],['shell']]:
            p=subprocess.run([DRIVER,str(self.config),'pce',*args],env=self.env,capture_output=True,text=True,timeout=3)
            self.assertEqual(p.returncode,2)
        p=subprocess.run([DRIVER,str(self.config),'pce','version'],env=self.env,capture_output=True,text=True)
        self.assertEqual(p.stdout.strip(),'pce 1.0.0')
    def test_sections_help_typo_and_idle_are_local(self):
        t=self.start(implicit=True)
        t.command('enter vm','pce(vm)> ')
        out=t.command('help','pce(vm)> ')
        self.assertIn('stop',out)
        out=t.command('sta','pce(vm)> ')
        self.assertIn('Ambiguous',out)
        out=t.command('stpo 1','pce(vm)> ')
        self.assertIn('stop',out)
        t.command('stop ?','pce(vm)> ')
        t.command('end')
        t.command('enter vdi','pce(vdi)> ')
        t.command('enter template','pce(vdi/template)> ')
        t.command('exit','pce(vdi)> ')
        t.command('end')
        self.assertEqual(self.calls(),[])
        t.send('quit\r'); self.assertEqual(t.finish(),0)
    def test_tab_names_no_backend_until_enter_and_quotes(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        t.send('info Data\t'); t.expect('Names are not loaded')
        t.send('\x03'); t.prompt('pce(vm)> ')
        self.assertEqual(self.calls(),[])
        t.command('list','pce(vm)> '); count=len(self.calls())
        t.send('info Data\t'); out=t.expect('"Database Server"')
        self.assertEqual(len(self.calls()),count)
        t.send('\r'); out=t.prompt('pce(vm)> ')
        self.assertIn('VM #1',out)
        self.assertGreater(len(self.calls()),count)
        t.send('info DB\t'); t.expect('Prod')
        t.send('\r'); self.assertIn('VM #2',t.prompt('pce(vm)> '))
        t.send('info 雪\t'); t.expect('雪サーバー')
        t.send('\r'); self.assertIn('VM #3',t.prompt('pce(vm)> '))
    def test_history_editing_and_ctrl_c_d(self):
        t=self.start(); t.command('version')
        t.send('\x1b[A\r'); self.assertIn('pce 1.0.0',t.prompt())
        t.send('verison\x15version\r'); self.assertIn('pce 1.0.0',t.prompt())
        t.send('garbage\x03'); t.prompt()
        t.send('\x04'); self.assertEqual(t.finish(),0)
    def test_bad_quotes_operators_and_paste_never_execute(self):
        t=self.start()
        for line in ['vms; quit','vm info "broken']:
            out=t.command(line); self.assertTrue('not supported' in out or 'nothing executed' in out)
        t.send(b'\x1b[200~vms\nquit\x1b[201~\r')
        self.assertIn('multiline',t.prompt())
        t.send(b'\x1b[200~'+b'a'*5000+b'\x1b[201~\r')
        self.assertIn('4096',t.prompt())
        self.assertEqual(self.calls(),[])
    def test_confirmation_cancel_and_backend_interrupt(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        t.send('stop 1\r'); t.expect('[y/N] '); t.send('n\n')
        self.assertIn('aborted',t.prompt('pce(vm)> '))
        self.assertFalse(any(x['module']=='vm' for x in self.calls()))
        t.send('stop 1\r'); t.expect('[y/N] '); t.send('\x03'); t.prompt('pce(vm)> ')
        self.mode.write_text('slow')
        t.send('list\r')
        deadline=time.monotonic()+2
        before=len(self.calls())
        while len(self.calls())<=before and time.monotonic()<deadline: time.sleep(.01)
        t.send('\x03'); out=t.prompt('pce(vm)> ')
        self.assertIn('Interrupted',out)
        self.mode.write_text('ok'); t.command('do version','pce(vm)> ')
    def test_password_history_and_cache_invalidation(self):
        t=self.start(); t.command('enter vm','pce(vm)> '); t.command('list','pce(vm)> ')
        t.send('login operator\r'); t.expect('Password: '); t.send('PASSWORD_SECRET\n')
        self.assertIn('Login successful',t.prompt('pce(vm)> '))
        self.assertNotIn(b'PASSWORD_SECRET',t.all)
        t.send('info Data\t'); t.expect('Names are not loaded'); t.send('\x03'); t.prompt('pce(vm)> ')
        self.assertNotIn('PASSWORD_SECRET',json.dumps(self.records()))
        self.assertNotIn('NEW_TOKEN_SECRET',json.dumps(self.records()))
        t.command('list','pce(vm)> ')
        self.mode.write_text('expired'); t.command('list','pce(vm)> ')
        t.send('info Data\t'); t.expect('Names are not loaded'); t.send('\x03'); t.prompt('pce(vm)> ')
    def test_refresh_and_empty_inventory_replace(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        out=t.command('refresh','pce(vm)> ')
        self.assertIn('refreshed',out); self.assertNotIn('Total:',out)
        out=t.command('cache status','pce(vm)> '); self.assertIn('5 suggestions',out)
        self.mode.write_text('empty'); t.command('refresh','pce(vm)> ')
        out=t.command('cache status','pce(vm)> '); self.assertIn('0 suggestions',out)
    def test_session_logging_and_settings_between_commands(self):
        t=self.start(); t.command('version'); t.command('version')
        rows=self.records()
        self.assertEqual(len({x['session_id'] for x in rows}),1)
        ends=[x for x in rows if x['event']=='command.finished']
        self.assertEqual(len({x['run_id'] for x in ends}),2)
        self.config.write_text(f'logging.enabled=false\nlogging.directory={self.root / "logs"}\n')
        before=(self.root/'logs/pce.log').read_bytes()
        t.command('version')
        self.assertEqual((self.root/'logs/pce.log').read_bytes(),before)
        self.config.write_text(f'logging.enabled=true\nlogging.directory={self.root / "logs"}\n')
        t.command('version')
        self.assertGreater((self.root/'logs/pce.log').stat().st_size,len(before))
    def test_password_cancel_restores_echo(self):
        t=self.start()
        t.send('login operator\r'); t.expect('Password: ')
        t.send('DO_NOT_SAVE'); t.send('\x03'); t.prompt()
        self.assertFalse(any(c['operation']=='login' for c in self.calls()))
        self.assertNotIn(b'DO_NOT_SAVE',t.all)
        self.assertIn('pce 1.0.0',t.command('version'))

    def test_vdi_template_cache_independent_and_duplicates(self):
        t=self.start(); t.command('enter vm','pce(vm)> '); t.command('list','pce(vm)> ')
        count=len(self.calls())
        t.send('info Dup\t'); out=t.expect('00000005-1111-1111-1111-111111111111')
        self.assertIn('00000004-1111-1111-1111-111111111111',out)
        self.assertEqual(len(self.calls()),count)
        t.send('\x03'); t.prompt('pce(vm)> ')
        t.command('enter vdi','pce(vdi)> '); t.command('list','pce(vdi)> ')
        count=len(self.calls())
        t.send('info Desk\t'); t.expect('"Desk One"')
        self.assertEqual(len(self.calls()),count)
        t.send('\x03'); t.prompt('pce(vdi)> ')
        t.command('enter template','pce(vdi/template)> ')
        t.send('info Temp\t'); t.expect('"Template One"')
        self.assertEqual(len(self.calls()),count)
        t.send('\x03'); t.prompt('pce(vdi/template)> ')
        out=t.command('cache status','pce(vdi/template)> ')
        self.assertIn('VM: 5 suggestions',out)

    def test_option_completion_and_no_log_override(self):
        t=self.start()
        t.send('--query-concurrency\t'); t.expect('--query-concurrency ')
        t.send('1 '); t.send('version\r')
        self.assertIn('pce 1.0.0',t.prompt())
        ends=[r for r in self.records() if r['event']=='command.started']
        self.assertEqual(ends[-1]['query_concurrency'],1)
        before=(self.root/'logs/pce.log').read_bytes()
        t.command('--no-log version')
        self.assertEqual(before,(self.root/'logs/pce.log').read_bytes())

    def test_no_idle_queries_or_busy_loop(self):
        t=self.start()
        def ticks():
            stat=Path(f'/proc/{t.pid}/stat').read_text().split()
            return int(stat[13])+int(stat[14])
        before=ticks()
        time.sleep(.25)
        self.assertLessEqual(ticks()-before,2)
        self.assertEqual(self.calls(),[])

    def test_embedded_nul_in_paste_rejected(self):
        t=self.start()
        t.send(b'\x1b[200~vms\x00ignored\x1b[201~\r')
        self.assertIn('Control characters',t.prompt())
        self.assertEqual(self.calls(),[])

    def test_external_token_change_invalidates_cache(self):
        t=self.start(); t.command('enter vm','pce(vm)> '); t.command('list','pce(vm)> ')
        self.token.write_text('DIFFERENT_TOKEN')
        t.command('do version','pce(vm)> ')
        t.send('info Data\t'); t.expect('Names are not loaded')
        t.send('\x03'); t.prompt('pce(vm)> ')

    def test_hangup_during_backend_cancels_children(self):
        t=self.start(); self.mode.write_text('slow')
        t.send('vms\r')
        deadline=time.monotonic()+2
        while not self.calls() and time.monotonic()<deadline: time.sleep(.01)
        os.kill(t.pid,signal.SIGHUP)
        self.assertEqual(t.finish(),129)

    def test_zero_terminal_width_falls_back_without_query(self):
        self.t=Terminal([DRIVER,str(self.config),'pce','shell'],self.env,columns=0)
        self.assertIn('pce 1.0.0',self.t.command('version'))
        self.assertEqual(self.calls(),[])

    def test_sigterm_at_password_restores_echo(self):
        t=self.start(); t.send('login operator\r'); t.expect('Password: ')
        os.kill(t.pid,signal.SIGTERM)
        self.assertEqual(t.finish(),143)
        attrs=termios.tcgetattr(t.fd)
        self.assertTrue(attrs[3]&termios.ICANON)
        self.assertTrue(attrs[3]&termios.ECHO)

    def test_sigterm_restores_terminal(self):
        t=self.start()
        os.kill(t.pid,signal.SIGTERM)
        self.assertEqual(t.finish(),143)
        attrs=termios.tcgetattr(t.fd)
        self.assertTrue(attrs[3]&termios.ICANON)
        self.assertTrue(attrs[3]&termios.ECHO)

if __name__=='__main__': unittest.main()
