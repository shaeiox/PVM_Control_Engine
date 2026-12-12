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
import unicodedata

DRIVER = str(Path(sys.argv.pop(1)).resolve())
FAKE = r'''#!/usr/bin/python3
import json, os, sys, time
from pathlib import Path
mode=Path(os.environ['MODE']).read_text()
with open(os.environ['TRACE'],'a') as f:
    f.write(json.dumps({'module':sys.argv[1], 'operation':sys.argv[2]})+'\n')
if sys.argv[2]=='login':
    if mode=='badlogin':
        print('<response><status>error</status></response>')
        sys.exit(0)
    print('<response><status>success</status><description>NEW_TOKEN_SECRET</description></response>')
    sys.exit(0)
if mode=='slow': time.sleep(4)
if mode=='expired' or (mode=='expired_action' and sys.argv[1]=='vm'):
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
if sys.argv[2]=='objects':
    print('<sball-config><node><name>test-cluster</name><id>test-node</id></node></sball-config>')
print('</response>')
'''
ENABLE=b'\x1b[?2004h'

def rendered_rows(data, columns):
    """Replay the editor's small VT subset, not just strip ANSI escapes.

    Erase/cursor movements must take effect to detect notices overwriting the
    input. Keep scrollback rows, so wrapping and transcript order are testable.
    """
    text=data.decode('utf8') if isinstance(data,bytes) else data
    rows=[[' ']*columns]; row=col=0; i=0
    def ensure():
        while len(rows)<=row: rows.append([' ']*columns)
    while i<len(text):
        c=text[i]; i+=1
        if c=='\x1b':
            match=re.match(r'\[([0-9;?]*)([A-Za-z~])',text[i:])
            if not match: raise AssertionError(f'Unsupported VT sequence: {text[i:]!r}')
            i+=len(match[0]); args,op=match.groups()
            if args=='?2004' and op in 'hl': continue
            n=int(args or '1')
            if op=='A': row=max(0,row-n)
            elif op=='B': row+=n
            elif op=='C': col=min(columns-1,col+n)
            elif op=='D': col=max(0,col-n)
            elif op=='K' and args in ('','0'):
                ensure(); rows[row][col:]=[' ']*(columns-col)
            else: raise AssertionError(f'Unsupported VT command: {match[0]!r}')
        elif c=='\r': col=0
        elif c=='\n': row+=1
        elif c=='\x07': pass
        else:
            width=0 if unicodedata.combining(c) else 2 if unicodedata.east_asian_width(c) in 'WF' else 1
            if width==0:
                ensure()
                if col: rows[row][min(col,columns)-1]+=c
                continue
            if col+width>columns: row+=1; col=0
            ensure(); rows[row][col]=c
            if width==2: rows[row][col+1]=''
            col+=width
        ensure()
    return [''.join(line).rstrip() for line in rows]

class Terminal:
    def __init__(self,args,env,columns=100,wait_prompt=True):
        self.pid,self.fd=pty.fork()
        if self.pid==0:
            fcntl.ioctl(0,termios.TIOCSWINSZ,struct.pack('HHHH',24,columns,0,0))
            os.execve(DRIVER,args,env)
        self.buffer=b''
        self.all=b''
        self.status=None
        if wait_prompt: self.prompt()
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
        deadline=time.monotonic()+5
        while True:
            pid,status=os.waitpid(self.pid,os.WNOHANG)
            if pid: break
            if time.monotonic()>deadline: raise AssertionError('Shell did not exit')
            time.sleep(.01)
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
    def all_calls(self):
        return [json.loads(x) for x in self.trace.read_text().splitlines()] if self.trace.exists() else []
    def calls(self):
        # Inventory/action assertions exclude the single startup identity check.
        return [c for c in self.all_calls() if c['operation']!='whoami']
    def start_login(self):
        self.t=Terminal([DRIVER,str(self.config),'pce','shell'],self.env,wait_prompt=False)
        self.t.expect('Username: ')
        return self.t
    def authenticate(self,t):
        t.send('operator\n'); t.expect('Password: '); t.send('PASSWORD_SECRET\n')
        return t.prompt()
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
        t.command('enter template','pce(template)> ')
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
    def test_history_lists_errors_duplicates_and_arrow_recall(self):
        t=self.start()
        lines=['verison','vm info "broken','vms; quit','--query-concurrency bad vms',
               'help','version','version']
        for line in lines: t.command(line)
        # Every Enter, including duplicates and parser errors, is recallable.
        for line in reversed(lines):
            t.send('\x1b[A'); t.expect('pce> '+line)
        t.send('\x03'); t.prompt()
        out=t.command('history')
        for i,line in enumerate(lines+['history'],1):
            self.assertIn(f'{i}  {line}\r\n',out)
        self.assertEqual(self.calls(),[])

    def test_history_failed_backend_confirmation_and_section_commands(self):
        t=self.start(); t.command('enter vm','pce(vm)> '); self.mode.write_text('error')
        self.assertIn('Error:',t.command('list','pce(vm)> ')); self.mode.write_text('ok')
        t.command('stpo 1','pce(vm)> ')
        t.send('stop 1\r'); t.expect('[y/N] '); t.send('n\n'); t.prompt('pce(vm)> ')
        count=len(self.all_calls())
        t.send('\x1b[A'); t.expect('pce(vm)> stop 1')
        t.send('\x03'); t.prompt('pce(vm)> ')
        out=t.command('history','pce(vm)> ')
        for i,line in enumerate(['enter vm','list','stpo 1','stop 1','history'],1):
            self.assertIn(f'{i}  {line}\r\n',out)
        self.assertNotRegex(out,r'(?m)^\d+  n\r?$')
        self.assertEqual(len(self.all_calls()),count) # recall cannot run a power action

    def test_history_draft_restore_and_immutable_submitted_entries(self):
        t=self.start(); t.command('version'); t.command('help')
        t.send('draft\x1b[A'); t.expect('pce> help')
        t.send('x\x1b[A'); t.expect('pce> version')
        t.send('\x1b[B'); t.expect('pce> help')
        t.send('\x1b[B'); t.expect('pce> draft')
        t.send('\x03'); t.prompt()
        out=t.command('history')
        self.assertIn('1  version\r\n2  help\r\n3  history\r\n',out)
        self.assertNotIn('helpx',out)
        self.assertNotIn('draft',out)

    def test_history_clear_and_unsafe_or_cancelled_input(self):
        t=self.start(); t.command('version'); t.command('history clear')
        # Up on cleared history must not restore either version or history clear.
        start=len(t.all)
        t.send('\x1b[A\r'); t.prompt()
        self.assertNotIn(b'version',t.all[start:])
        t.send('cancelled-input\x03'); t.prompt()
        t.send(b'\x1b[200~vms\x00junk\x1b[201~\r'); t.prompt()
        t.send(b'\x1b[200~vms\nquit\x1b[201~\r'); t.prompt()
        t.send(b'\x1b[200~'+b'x'*5000+b'\x1b[201~\r'); t.prompt()
        out=t.command('history')
        self.assertIn('1  history\r\n',out)
        self.assertNotRegex(out,r'(?m)^2  ')
        self.assertEqual(self.calls(),[])

    def test_history_authentication_and_token_change_clear_entries(self):
        t=self.start(); t.command('verison')
        t.send('login operator\r'); t.expect('Password: '); t.send('PASSWORD_SECRET\n'); t.prompt()
        out=t.command('history')
        self.assertIn('1  history\r\n',out)
        self.assertNotIn('verison',out)
        self.assertNotIn('PASSWORD_SECRET',out)
        self.assertNotRegex(out,r'(?m)^\d+  login')
        t.command('another-typo')
        self.token.write_text('REPLACED_TOKEN')
        t.command('version') # boundary detects replacement after this command
        out=t.command('history')
        self.assertIn('1  history\r\n',out)
        self.assertNotIn('another-typo',out)

    def test_history_navigation_cannot_truncate_unsafe_draft_into_command(self):
        t=self.start(); t.command('version')
        for draft in [b'vms\x00junk',b'vms\nquit']:
            t.send(b'\x1b[200~'+draft+b'\x1b[201~\x1b[A\x1b[B\r')
            self.assertIn('Control characters and multiline input are not supported.',t.prompt())
        self.assertEqual(self.calls(),[])
        out=t.command('history')
        self.assertIn('1  version\r\n2  history\r\n',out)

    def test_unicode_history_has_ltr_display_without_changing_recall(self):
        t=self.start()
        lines=['فارسی', 'سرور اصلی 123', 'سرور vm-12 (test)']
        for line in lines: t.command(line)
        out=t.command('history')
        for i,line in enumerate(lines,1):
            self.assertIn(f'\u200e{i}  \u2066{line}\u2069\r\n',out)
        self.assertIn('4  history\r\n',out) # ASCII rows keep their existing format
        t.send('\x1b[A'); t.expect('pce> history')
        start=len(t.all)
        for line in reversed(lines):
            t.send('\x1b[A'); t.expect('pce> '+line)
        t.send('\x03'); t.prompt()
        for mark in ['\u200e','\u2066','\u2069']:
            self.assertNotIn(mark.encode(),t.all[start:])
        self.assertEqual(self.calls(),[])

    def test_history_recalled_typo_can_be_corrected_and_run_once(self):
        t=self.start(); t.command('verison')
        t.send('\x1b[A'); t.expect('pce> verison')
        t.send('\x15version\r'); out=t.prompt()
        self.assertEqual(out.count('pce 1.0.0'),1)
        out=t.command('history')
        self.assertIn('1  verison\r\n2  version\r\n3  history\r\n',out)
        self.assertEqual(self.calls(),[])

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
        self.mode.write_text('expired'); t.send('list\r'); t.expect('Username: ')
        self.assertFalse(self.token.exists())
        self.mode.write_text('ok'); self.authenticate(t)
        t.command('enter vm','pce(vm)> ')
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
        self.assertEqual(len({x['run_id'] for x in ends}),3) # startup validation + two commands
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
        t.command('enter template','pce(template)> ')
        t.send('info Temp\t'); t.expect('"Template One"')
        self.assertEqual(len(self.calls()),count)
        t.send('\x03'); t.prompt('pce(template)> ')
        out=t.command('cache status','pce(template)> ')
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
        t.send(b'\x1b[200~vms\x00ignored\x1b[201~\t\r')
        self.assertIn('Control characters',t.prompt())
        self.assertEqual(self.calls(),[])

    def test_external_token_change_invalidates_cache(self):
        t=self.start(); t.command('enter vm','pce(vm)> '); t.command('list','pce(vm)> ')
        self.token.write_text('DIFFERENT_TOKEN')
        t.command('do version','pce(vm)> ')
        t.send('info Data\t'); t.expect('Names are not loaded')
        t.send('\x03'); t.prompt('pce(vm)> ')

    def test_hangup_during_backend_cancels_children(self):
        t=self.start(); t.command('enter vm','pce(vm)> '); self.mode.write_text('slow')
        t.send('list\r')
        deadline=time.monotonic()+2
        while not self.calls() and time.monotonic()<deadline: time.sleep(.01)
        self.assertTrue(self.calls(), 'backend did not start')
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

    def test_startup_missing_token_prompts_and_keeps_password_private(self):
        self.token.unlink()
        t=self.start_login()
        self.assertEqual(self.all_calls(),[])
        self.authenticate(t)
        self.assertTrue(self.token.exists())
        self.assertEqual([c['operation'] for c in self.all_calls()],['login'])
        self.assertNotIn(b'PASSWORD_SECRET',t.all)
        self.assertNotIn('PASSWORD_SECRET',json.dumps(self.records()))
        t.send('\x1b[A\r')
        t.prompt() # login was not placed in command history
        self.assertEqual(len(self.calls()),1)

    def test_startup_empty_token_and_login_retry(self):
        self.token.write_text('   \n')
        self.mode.write_text('badlogin')
        t=self.start_login()
        t.send('operator\n'); t.expect('Password: '); t.send('bad\n')
        t.expect('Username: ')
        self.assertFalse(self.token.exists())
        self.mode.write_text('ok'); self.authenticate(t)
        self.assertEqual([c['operation'] for c in self.all_calls()],['login','login'])

    def test_startup_invalid_token_and_valid_token_probe(self):
        self.mode.write_text('expired')
        t=self.start_login()
        self.assertEqual([c['operation'] for c in self.all_calls()],['whoami'])
        self.assertFalse(self.token.exists())
        self.mode.write_text('ok'); self.authenticate(t)
        count=len(self.all_calls())
        t.command('version'); t.command('enter vm','pce(vm)> ')
        self.assertEqual(len(self.all_calls()),count)

    def test_validation_backend_failure_retains_token(self):
        self.mode.write_text('error')
        self.t=Terminal([DRIVER,str(self.config),'pce','shell'],self.env,wait_prompt=False)
        self.t.expect('token retained')
        self.assertEqual(self.t.finish(),1)
        self.assertEqual(self.token.read_text(),'TOKEN_SECRET')
        self.assertEqual([c['operation'] for c in self.all_calls()],['whoami'])

    def test_expiry_does_not_replay_power_and_clears_history(self):
        t=self.start(); t.command('enter vm','pce(vm)> '); t.command('list','pce(vm)> ')
        self.mode.write_text('expired'); t.send('stop 1 --yes\r')
        t.expect('Username: ')
        before=len(self.calls())
        self.mode.write_text('ok'); self.authenticate(t)
        self.assertEqual(len(self.calls()),before+1) # login only, no replay
        self.assertFalse(any(c['module']=='vm' for c in self.calls()))
        t.send('\x1b[A\r'); t.prompt()
        self.assertEqual(len(self.calls()),before+1)
        self.assertIn('not loaded',t.command('cache status'))

    def test_deleted_token_and_explicit_logout_prompt_again(self):
        t=self.start(); self.token.unlink()
        t.send('vms\r'); t.expect('Username: '); self.authenticate(t)
        self.assertFalse(any(c['operation']=='objects' for c in self.calls()))
        t.send('logout\r'); t.expect('Username: ')
        t.send('\x04'); self.assertEqual(t.finish(),0)

    def test_automatic_password_cancel_and_signals_restore_terminal(self):
        self.token.unlink(); t=self.start_login()
        t.send('operator\n'); t.expect('Password: ')
        t.send('SECRET'); t.send('\x03')
        self.assertEqual(t.finish(),0)
        self.assertTrue(termios.tcgetattr(t.fd)[3]&termios.ECHO)
        self.assertEqual(self.calls(),[])

    def completion_screen(self,t,start,columns=100):
        return rendered_rows(b'pce(vm)> '+t.all[start:],columns)

    def test_tab_notice_preserves_input_and_editing(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        start=len(t.all)
        notice='Unknown command. Nothing executed; use the full command or Tab.'
        t.send('zzzzzzz\t'); t.expect(notice); t.expect('pce(vm)> zzzzzzz')
        self.assertEqual(self.completion_screen(t,start),
                         ['pce(vm)> zzzzzzz',notice,'pce(vm)> zzzzzzz'])
        # Editing the new prompt cannot erase the old input/notice.
        t.send('x\x7f\x03'); t.prompt('pce(vm)> ')
        self.assertEqual(self.completion_screen(t,start)[:3],
                         ['pce(vm)> zzzzzzz',notice,'pce(vm)> zzzzzzz'])
        self.assertEqual(len(self.all_calls()),1) # startup only; Tab never fetches
        # The visual copy was not submitted to history: Up still recalls enter vm.
        t.send('\x1b[A'); t.expect('pce(vm)> enter vm')
        t.send('\x03'); t.prompt('pce(vm)> ')

    def test_complete_notice_below_input_once_and_enter_executes_once(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        start=len(t.all)
        notice='Command complete. Press Enter to execute.'
        t.send('do version '+('\t'*5)); t.expect(notice); t.expect('pce(vm)> do version ')
        self.assertEqual(self.completion_screen(t,start),
                         ['pce(vm)> do version',notice,'pce(vm)> do version'])
        t.send('\r'); t.prompt('pce(vm)> ')
        self.assertEqual(t.all[start:].count(notice.encode()),1)
        self.assertEqual(t.all[start:].count(b'pce 1.0.0'),1)
        self.assertEqual(len(self.all_calls()),1)

    def test_tab_menu_preserves_input_and_common_prefix(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        start=len(t.all)
        t.send('s\t'); t.expect('  stop'); t.expect('pce(vm)> s')
        t.send('\x03'); t.prompt('pce(vm)> ')
        rows=self.completion_screen(t,start)
        self.assertEqual(rows[:4],['pce(vm)> s','  start','  status','  stop'])
        self.assertEqual(rows[4],'pce(vm)> st') # common prefix remains editable
        self.assertEqual(len(self.all_calls()),1)

    def test_tab_notice_wrapping_utf8_and_exact_margin(self):
        for text in ['cluster'+'x'*64, 'ناشناخته'*5, '未知'*12, 'cluster'+'x'*24]:
            with self.subTest(text=text):
                # prompt(9) + the final ASCII case(31) exactly fills 40 columns.
                self.t=Terminal([DRIVER,str(self.config),'pce','shell'],self.env,columns=40)
                t=self.t; t.command('enter vm','pce(vm)> ')
                start=len(t.all)
                t.send(text+'\t'); t.expect('Nothing executed; use the full command or Tab.')
                t.expect('pce(vm)> '+text)
                actual=self.completion_screen(t,start,40)
                expected=rendered_rows('pce(vm)> '+text+'\r\n'+
                    'Unknown command. Nothing executed; use the full command or Tab.\r\n'+
                    'pce(vm)> '+text,40)
                # The renderer can keep a blank cursor row at the exact margin.
                self.assertEqual([r for r in actual if r],[r for r in expected if r])
                # No blank gap before the message, including the exact margin.
                self.assertNotIn('',actual[:-1])
                t.send('x\x7f\x03'); t.prompt('pce(vm)> ')
                self.assertEqual(self.completion_screen(t,start,40)[:len(expected)-1],expected[:-1])
                t.close(); self.t=None
        self.assertFalse(self.calls())

    def test_repeated_tab_commits_and_advances_without_reverting(self):
        t=self.start()
        t.send('enter v\t'); t.expect('  vm')
        t.send('m\t\t\t\r'); t.prompt('pce(vm)> ')
        t.send('ref\t\t\t\r')
        out=t.prompt('pce(vm)> ')
        self.assertIn('Command complete. Press Enter to execute.',out)
        self.assertIn('refreshed',out)
        count=len(self.all_calls())
        t.send('info Data\t\t\t')
        t.expect('Command complete. Press Enter to execute.')
        self.assertEqual(len(self.all_calls()),count)
        t.send('\r'); self.assertIn('VM #1',t.prompt('pce(vm)> '))

    def test_repeated_ambiguous_tab_does_not_duplicate_menu(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        start=len(t.all)
        t.send('st'+('\t'*10)+'\x03'); t.prompt('pce(vm)> ')
        output=t.all[start:]
        for value in [b'  start',b'  status',b'  stop']:
            self.assertEqual(output.count(value),1,output)
        self.assertEqual(len(self.all_calls()),1) # startup only

    def test_ready_power_never_inserts_yes_implicitly(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        t.send('stop 1 '+('\t'*5)+'\r'); out=t.expect('[y/N] ')
        self.assertEqual(out.count('Command complete. Press Enter to execute.'),1)
        t.send('n\n'); t.prompt('pce(vm)> ')
        self.assertFalse(any(c['module']=='vm' for c in self.calls()))

    def test_typos_across_levels_options_aliases_and_config(self):
        t=self.start()
        for section,line,hint in [('vm','stpo','stop'),('template','strta 1','start'),
                                 ('vm','stop 1 --yse','--yes'),('vm','--debgu version','--debug'),
                                 ('setting','config set logging.levle debug','logging.level'),
                                 ('setting','config set logging.level debgu','debug'),
                                 ('setting','logs level debgu','debug'),('vm','vm-stauts','vm-status')]:
            prompt=f'pce({section})> '
            t.command('enter '+section,prompt)
            out=t.command(line,prompt)
            self.assertIn('Candidates:',out)
            self.assertIn(hint,out)
        self.assertIn('enter',t.command('entet vdi','pce(vm)> '))
        self.assertEqual(len(self.all_calls()),1)

    def test_expiry_at_mutation_never_replays_action(self):
        t=self.start(); t.command('enter vm','pce(vm)> '); self.mode.write_text('expired_action')
        t.send('stop 1 --yes\r'); t.expect('Username: ')
        actions=[c for c in self.calls() if c['module']=='vm']
        self.assertEqual(len(actions),1)
        self.mode.write_text('ok'); self.authenticate(t)
        self.assertEqual([c for c in self.calls() if c['module']=='vm'],actions)

    def test_backend_command_failure_does_not_logout(self):
        t=self.start(); t.command('enter vm','pce(vm)> '); self.mode.write_text('error')
        self.assertIn('Error:',t.command('list','pce(vm)> '))
        self.assertEqual(self.token.read_text(),'TOKEN_SECRET')
        self.assertFalse(any(c['operation']=='login' for c in self.calls()))

    def test_external_invalid_token_rechecked_at_boundary(self):
        t=self.start(); self.token.write_text('REPLACED_TOKEN'); self.mode.write_text('expired')
        t.send('version\r'); t.expect('Username: ')
        self.assertEqual([c['operation'] for c in self.all_calls()],['whoami','whoami'])
        self.mode.write_text('ok'); self.authenticate(t)

    def test_automatic_username_hangup_restores_terminal(self):
        self.token.unlink(); t=self.start_login()
        os.kill(t.pid,signal.SIGHUP)
        self.assertEqual(t.finish(),129)
        attrs=termios.tcgetattr(t.fd)
        self.assertTrue(attrs[3]&termios.ECHO)
        self.assertTrue(attrs[3]&termios.ICANON)

    def test_common_prefix_menu_is_not_repeated_and_edit_resets_it(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        start=len(t.all)
        t.send('s'+('\t'*10)+'\x03'); t.prompt('pce(vm)> ')
        self.assertEqual(t.all[start:].count(b'  start'),1)
        t.send('st\t'); t.expect('  start')
        t.send('\x7ft\t'); t.expect('  start') # editing enables a new menu
        t.send('\x03'); t.prompt('pce(vm)> ')

    def test_do_prefix_flags_and_alias_completion(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        t.send('do --debug ver\t\t\r')
        self.assertIn('pce 1.0.0',t.prompt('pce(vm)> '))
        t.send('vm-inf\t1\r'); self.assertIn('VM #1',t.prompt('pce(vm)> '))
        t.send('do --debug logout\r'); t.expect('Username: ')
        self.authenticate(t)
        t.send('\x1b[A\r'); t.prompt()
        self.assertEqual(sum(c['operation']=='login' for c in self.calls()),1)

    def test_public_commands_work_directly_in_every_section(self):
        t=self.start()
        for section in ['vm','vdi','template','setting']:
            prompt=f'pce({section})> '
            t.command('enter '+section,prompt)
            before=len(self.calls())
            self.assertIn('pce 1.0.0',t.command('version',prompt))
            self.assertIn('logging.level=',t.command('logs status',prompt))
            self.assertIn('logging.directory=',t.command('config show',prompt))
            self.assertIn('Template:',t.command('cache status',prompt))
            self.assertIn('history',t.command('history',prompt))
            self.assertEqual(len(self.calls()),before)
            self.assertIn('test-cluster',t.command('cluster',prompt))
            t.command('whoami',prompt)
            self.assertEqual(len(self.all_calls()),1+2*(['vm','vdi','template','setting'].index(section)+1))
        t.command('exit') # Setting exits to root, not Template/VDI.

    def test_scope_denials_never_reach_backend_or_change_settings(self):
        t=self.start(); original=self.config.read_bytes()
        for section in [None,'vm','vdi','template','setting']:
            prompt='pce> ' if section is None else f'pce({section})> '
            if section: t.command('enter '+section,prompt)
            cases=[('vm stop 1 --yes','vm'),('vms','vm'),('vm-info 1','vm'),
                   ('vdis','vdi'),('vdi template','template'),('refresh vm','vm'),
                   ('logs enable','setting'),('logs disable','setting'),
                   ('logs level debug','setting'),('config set logging.level debug','setting')]
            for command,required in cases:
                if section != required:
                    out=t.command('--no-log '+command,prompt)
                    self.assertIn('Use: enter '+required,out)
                    self.assertIn('Nothing executed',out)
                # do is Public-only even when already inside the required section.
                out=t.command('do --no-log '+command,prompt)
                self.assertIn('Use: enter '+required,out)
            self.assertEqual(self.config.read_bytes(),original)
            self.assertEqual(self.calls(),[])

    def test_categorized_help_and_cross_section_help_are_read_only(self):
        t=self.start(); original=self.config.read_bytes()
        out=t.command('help')
        self.assertIn('PUBLIC COMMANDS',out)
        self.assertNotIn('Power\r\n',out)
        self.assertNotIn('  logs enable',out)
        self.assertIn('List all commands grouped by category',t.command('commands ?'))
        out=t.command('commands')
        for title in ['PUBLIC','VM','VDI','TEMPLATE','SETTING']:
            self.assertEqual(out.count(title+' COMMANDS'),1)
        self.assertIn('logs level <info|debug>',out)
        t.command('enter vm','pce(vm)> ')
        out=t.command('help','pce(vm)> ')
        self.assertIn('VM COMMANDS',out)
        self.assertIn('PUBLIC COMMANDS',out)
        self.assertNotIn('SETTING COMMANDS',out)
        for command in ['help logs level','logs level ?','logs level debug ?',
                        'help config set','help vdi template','help setting-unknown']:
            out=t.command(command,'pce(vm)> ')
            if 'unknown' in command: self.assertIn('No matching command help',out)
            else: self.assertTrue('SETTING COMMANDS' in out or 'TEMPLATE COMMANDS' in out)
        self.assertEqual(self.config.read_bytes(),original)
        self.assertEqual(self.calls(),[])

    def test_question_lists_only_current_section_help_also_lists_public(self):
        t=self.start(); original=self.config.read_bytes()
        root=t.command('?')
        self.assertIn('PUBLIC COMMANDS',root)
        self.assertIn('  cluster',root)
        for section,title in [('vm','VM'),('vdi','VDI'),('template','TEMPLATE'),('setting','SETTING')]:
            prompt=f'pce({section})> '
            t.command('enter '+section,prompt)
            for command in ['?', '--no-log ?']:
                out=t.command(command,prompt)
                self.assertIn(title+' COMMANDS',out)
                self.assertNotIn('PUBLIC COMMANDS',out)
                for public in ['  cluster', '  version', '  history', '  enter vm',
                               '  logs status', '  config show']:
                    self.assertNotIn(public,out)
                for other in ['VM','VDI','TEMPLATE','SETTING']:
                    if other != title: self.assertNotIn(other+' COMMANDS',out)
            for command in ['help','--help']:
                out=t.command(command,prompt)
                self.assertIn(title+' COMMANDS',out)
                self.assertIn('PUBLIC COMMANDS',out)
                self.assertIn('  cluster',out)
            # The narrow overview does not change permissions or targeted help.
            self.assertIn('Show cluster/node status',t.command('cluster ?',prompt))
            self.assertIn('logs level <info|debug>',t.command('logs level ?',prompt))
            out=t.command('do ?',prompt)
            self.assertIn('PUBLIC COMMANDS',out)
            self.assertNotIn(title+' COMMANDS',out)
        self.assertEqual(self.calls(),[])
        self.assertEqual(self.config.read_bytes(),original)

    def test_setting_level_persists_without_implicitly_enabling_logging(self):
        t=self.start(); t.command('enter setting','pce(setting)> ')
        self.assertIn('disabled',t.command('logs disable','pce(setting)> '))
        self.assertIn('saved',t.command('logs level debug','pce(setting)> '))
        status=t.command('logs status','pce(setting)> ')
        self.assertIn('logging.enabled=false',status)
        self.assertIn('logging.level=debug',status)
        saved=self.config.read_bytes()
        self.assertIn('Candidates:',t.command('logs level debgu','pce(setting)> '))
        t.command('logs level error','pce(setting)> ')
        t.command('logs level debug extra','pce(setting)> ')
        self.assertEqual(self.config.read_bytes(),saved)
        self.assertIn('saved',t.command('logs level info','pce(setting)> '))
        self.assertIn('logging.level=info',t.command('config show','pce(setting)> '))
        t.command('logs enable','pce(setting)> ')
        t.command('config set logging.level debug','pce(setting)> ')
        t.command('end')
        self.assertIn('logging.level=debug',t.command('logs status'))
        self.assertEqual(self.calls(),[])
        t.send('quit\r'); self.assertEqual(t.finish(),0); t.close(); self.t=None
        t=self.start()
        self.assertIn('logging.level=debug',t.command('logs status'))

    def test_setting_tab_and_public_tab_do_not_query_backend(self):
        t=self.start(); t.command('enter vm','pce(vm)> ')
        t.send('clu\t\t'); t.expect('Command complete. Press Enter to execute.')
        t.send('\x03'); t.prompt('pce(vm)> ')
        t.send('logs level \t'); t.expect('Use: enter setting')
        t.send('\x03'); t.prompt('pce(vm)> ')
        t.command('enter setting','pce(setting)> ')
        t.send('logs level \t'); t.expect('  debug'); t.expect('  info')
        t.send('de\t\r'); self.assertIn('saved',t.prompt('pce(setting)> '))
        self.assertIn('logging.level=debug',self.config.read_text())
        self.assertEqual(self.calls(),[])

    def test_sigterm_restores_terminal(self):
        t=self.start()
        os.kill(t.pid,signal.SIGTERM)
        self.assertEqual(t.finish(),143)
        attrs=termios.tcgetattr(t.fd)
        self.assertTrue(attrs[3]&termios.ICANON)
        self.assertTrue(attrs[3]&termios.ECHO)

if __name__=='__main__': unittest.main()
