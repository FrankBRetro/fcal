#!/usr/bin/env python3
"""Tests for FCal.   run.py SPASM-FOLDER FCAL.PRG [test names]
Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)

The program runs on the simulated Atari from the spasm project (tests/emu), driven by scripts: mouse, keys, and what has
to be on the screen. Its drive C: is a folder here, its clock says Wednesday 23 December 2026, 12:00. SHOTS=folder keeps the pictures."""
import glob, os, shutil, subprocess, sys, tempfile, unittest

SPASM, PRG = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
NAME = os.path.basename(PRG)
WORK = tempfile.mkdtemp(prefix='gem')
EMU = os.path.join(WORK, 'emu68')


class App(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp(dir=WORK)
        os.mkdir(os.path.join(self.d, 'CLIPBRD'))
        shutil.copy(PRG, os.path.join(self.d, NAME))

    def put(self, n, s):
        p = os.path.join(self.d, n)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'wb') as f:
            f.write(s if isinstance(s, bytes) else s.replace('\n', '\r\n').encode('latin-1'))

    def get(self, n, how='latin-1'):
        with open(os.path.join(self.d, n), 'rb') as f:
            s = f.read()
        return s.decode(how).replace('\r\n', '\n') if how else s

    def there(self, n):
        return os.path.exists(os.path.join(self.d, n))

    def run_(self, script, *args, multi=True, limit=9000, **env):
        self.put('../s', script)
        e = dict(os.environ, EMU_LONG='1', **{k: str(v) for k, v in env.items()})
        if multi:
            e.update(EMU_MULTI='1', EMU_MINT='1')
        r = subprocess.run([EMU, '-max', str(limit), '-gem', '../s', NAME, *args], cwd=self.d, env=e, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
        out = r.stdout.decode('latin-1')
        for p in glob.glob(os.path.join(self.d, '*.ppm')):
            if os.environ.get('SHOTS'):
                shutil.copy(p, os.path.join(os.environ['SHOTS'], self._testMethodName + '-' + os.path.basename(p)))
            os.remove(p)
        self.assertEqual(r.returncode, 0, out)
        self.assertNotIn('left open', out)
        return out

    MODES = {}, {'EMU_MONO': 1}, {'EMU_FONT': '8x8'}, {'EMU_FONT': '10x20'}


def ics(*parts):
    return 'BEGIN:VCALENDAR\nVERSION:2.0\n' + ''.join('BEGIN:%s\nUID:u%d\n%s\nEND:%s\n' % (k, i, t, k) for i, (k, t) in enumerate(parts)) + 'END:VCALENDAR\n'


SAMPLE = '''BEGIN:VCALENDAR
VERSION:2.0
PRODID:-//FCal//Atari//EN
BEGIN:VEVENT
UID:a1
DTSTAMP:20261223T000000
SUMMARY:Dentist
LOCATION:High Street 4
DTSTART:20261223T140000
DTEND:20261223T153000
CATEGORIES:Health
BEGIN:VALARM
ACTION:DISPLAY
DESCRIPTION:Dentist
TRIGGER:-PT30M
END:VALARM
END:VEVENT
BEGIN:VEVENT
UID:a2
DTSTAMP:19701225T000000
SUMMARY:Christmas
DTSTART;VALUE=DATE:19701225
DTEND;VALUE=DATE:19701226
CATEGORIES:Holiday
RRULE:FREQ=YEARLY
END:VEVENT
BEGIN:VEVENT
UID:a3
DTSTAMP:20261201T000000
SUMMARY:Team meeting
DTSTART:20261201T093000
DTEND:20261201T100000
CATEGORIES:Work
RRULE:FREQ=WEEKLY
END:VEVENT
BEGIN:VEVENT
UID:a4
DTSTAMP:20261228T000000
SUMMARY:Edinburgh
DTSTART;VALUE=DATE:20261228
DTEND;VALUE=DATE:20270102
CATEGORIES:Travel
END:VEVENT
BEGIN:VTODO
UID:t1
DTSTAMP:20261220T000000
SUMMARY:Send the parcel
DUE;VALUE=DATE:20261220
PRIORITY:1
STATUS:NEEDS-ACTION
END:VTODO
BEGIN:VTODO
UID:t2
DTSTAMP:19700101T000000
SUMMARY:Back up the hard disk
PRIORITY:5
STATUS:NEEDS-ACTION
END:VTODO
END:VCALENDAR
'''


class Tests(App):
    def test_views(self):
        for env in self.MODES:
            self.setUp()
            self.put('FCAL.ICS', SAMPLE)
            self.run_('expect December 2026\nexpect 14:00-15:30 Dentist\nshot a.ppm\nmenu Show|Week\nexpect Week 52\nexpect Wed 23\nexpect 14:00-15:30 Dentist\nshot b.ppm\nmenu Show|Agenda\nexpect Christmas\nexpect Edinburgh\nexpect 5 Jan 2027\nshot c.ppm\nmenu Show|Tasks\nexpect Send the parcel\nexpect 2026-12-20\nshot d.ppm\nkey ^N\nshot e.ppm\nkey Undo\nkey ^Q\n', **env)

    def test_new_event(self):                   # typed in, written at once, and there again the next time
        self.run_('expect nothing\nkey ^N\ntype Concert, with Ann\nkey Tab\ntype Usher Hall\nkey Tab\nkey Esc\ntype 19.30\nkey Tab\nkey Esc\ntype 2200\nclicktext Remind\n'.replace('clicktext Remind\n', '') + 'key Return\nexpect 19:30-22:00 Concert, with Ann\nkey ^Q\n')
        t = self.get('FCAL.ICS')
        for x in 'SUMMARY:Concert\\, with Ann\n', 'LOCATION:Usher Hall\n', 'DTSTART:20261223T193000\n', 'DTEND:20261223T220000\n', 'TRIGGER:-PT15M\n':
            self.assertIn(x, t)
        self.run_('expect 19:30-22:00 Concert\nkey ^L\nexpect Usher Hall\nkey ^Q\n')

    def test_bad_input(self):
        self.run_('key ^N\nkey Return\nexpect What is it\nkey Return\ntype X\nkey Tab\nkey Tab\nkey Esc\ntype soon\nkey Return\nexpect looks like 14:30\nkey Return\nkey Undo\nkey ^T\ntype Y\nkey Tab\ntype 31.2.2026\nkey Return\nexpect The day can\nkey Return\nkey Undo\nkey ^Q\n')
        self.assertFalse(self.there('FCAL.ICS'))

    def days(self, rule, first, frm, to, more=''):      # on which days is it? asked through the port
        self.put('T.ICS', ics(('VEVENT', 'DTSTART;VALUE=DATE:%s\nSUMMARY:E\nRRULE:%s%s' % (first, rule, more))))
        self.run_('rexx 0 IMPORT C:\\T.ICS\nexpect added\n'.replace('expect added\n', '') + 'rexx 0 LIST %s %s\nresult 1\nrexx 0 EXPORT C:\\OUT.CSV\nrexx 0 QUIT\n' % (frm, to), EMU_REXX=1)
        return [l.split(',')[0] for l in self.get('OUT.CSV').split('\n')[1:-1] if frm <= l[:10] <= to]

    def test_repeats(self):
        self.assertEqual(self.days('FREQ=DAILY;INTERVAL=3', '20261220', '2026-12-20', '2026-12-31'), ['2026-12-20', '2026-12-23', '2026-12-26', '2026-12-29'])
        self.assertEqual(self.days('FREQ=WEEKLY;INTERVAL=2;COUNT=3', '20261201', '2026-12-01', '2027-02-01'), ['2026-12-01', '2026-12-15', '2026-12-29'])
        self.assertEqual(self.days('FREQ=MONTHLY', '20260831', '2026-08-01', '2026-12-31'), ['2026-08-31', '2026-09-30', '2026-10-31', '2026-11-30', '2026-12-31'])
        self.assertEqual(self.days('FREQ=YEARLY', '20240229', '2026-01-01', '2027-12-01'), ['2026-02-28', '2027-02-28'])
        self.assertEqual(self.days('FREQ=DAILY;UNTIL=20261224T235900', '20261222', '2026-12-01', '2027-01-01', '\nEXDATE;VALUE=DATE:20261223'), ['2026-12-22', '2026-12-24'])

    def test_delete_one_of_many(self):
        self.put('FCAL.ICS', SAMPLE)
        self.run_('key ^G\ntype 29.12.2026\nkey Return\nexpect 09:30-10:00 Team meeting\nkey ^K\nexpect Week 53\n' + 'click 200 330\n'.replace('click 200 330\n', '') + 'key ^L\nclicktext Team meeting\nkey ^D\nexpect comes again\nshot a.ppm\nclicktext This\nabsent comes again\nkey ^D\nclicktext No\nkey ^Q\n')
        self.assertRegex(self.get('FCAL.ICS'), r'EXDATE:202\d+T093000\n')

    def test_address(self):                     # from FContact, or what stands for it
        self.put('PEER.TXT', 'FIND ann\t0\t2 Ann Smith|5 Joanna Bell\nADDRESS 5\t0\tJoanna Bell|1 Low Road|Leith\n')
        self.run_('key ^N\nclicktext Address\ntype ann\nkey Return\nkey Down\nkey Return\nexpect Joanna Bell\nexpect 1 Low Road, Leith\nkey Return\nkey ^Q\n', EMU_REXX=1, EMU_PEER='FCONTACT')
        self.assertIn('LOCATION:1 Low Road', self.get('FCAL.ICS'))

    def test_tasks(self):
        self.put('FCAL.ICS', SAMPLE)
        self.run_('key ^Y\nclicktext Back up\nclick 201 157\nabsent Back up\nclick 301 157\nexpect Back up\nkey ^T\ntype Buy milk\nkey Tab\ntype 24.12.2026\nkey Return\nexpect 2026-12-24\nshot a.ppm\nkey ^Q\n')
        t = self.get('FCAL.ICS')
        self.assertIn('STATUS:COMPLETED', t)
        self.assertIn('SUMMARY:Buy milk\nDUE;VALUE=DATE:20261224\n', t)

    def test_reminder(self):                    # it is 12:00
        self.put('FCAL.ICS', ics(('VEVENT', 'DTSTART:20261223T121000\nDTEND:20261223T130000\nSUMMARY:Lunch\nLOCATION:Cafe\nBEGIN:VALARM\nTRIGGER:-PT15M\nEND:VALARM')))
        self.run_('idle 300\nexpect Reminder\nexpect Lunch\nexpect Cafe\nshot a.ppm\nclicktext In 5\nidle 20\nkey ^Q\n')

    def test_letters_and_long_lines(self):      # UTF-8 outside, the Atari's letters inside
        self.put('FCAL.ICS', ics(('VEVENT', 'DTSTART;VALUE=DATE:20261223\nSUMMARY:Caf\xe9 f\xfcr M\xfcller\nDESCRIPTION:One\\ntwo\\, ' + 'x' * 40 + '\n  yes')).encode('utf-8'))
        self.run_('expect Caf\x82 f\x81r M\x81ller\nkey ^T\ntype T\nkey Return\nkey ^Q\n')
        t = self.get('FCAL.ICS', 'utf-8')
        self.assertIn('SUMMARY:Caf\xe9 f\xfcr M\xfcller\n', t)
        self.assertIn('DESCRIPTION:One\\ntwo\\, ' + 'x' * 40, t.replace('\n ', ''))
        self.assertLess(max(len(l) for l in t.split('\n')), 76)

    def test_import_copy_paste(self):           # the same file twice gives nothing twice; a copy goes to another day; a text becomes an event
        self.put('A.ICS', SAMPLE)
        self.run_('menu File|Import\nkey Esc\ntype A.ICS\nkey Return\nexpect 6 entries\nkey Return\nmenu File|Import\nkey Return\nexpect 6 entries\nkey Return\nkey ^L\nclicktext Dentist\nkey ^C\nkey ^G\ntype 24.12.2026\nkey Return\nkey ^V\nkey ^Q\n')
        t = self.get('FCAL.ICS')
        self.assertEqual(t.count('SUMMARY:Dentist'), 2)
        self.assertEqual(t.count('SUMMARY:Edinburgh'), 1)
        self.assertIn('DTSTART:20261224T140000', t)
        self.assertIn('Dentist, High Street 4', self.get('CLIPBRD/SCRAP.TXT'))

    def test_to_fsheet(self):
        self.put('FCAL.ICS', SAMPLE)
        self.put('APPS/FSHEET/FSHEET.PRG', 'x')
        out = self.run_('expect Dentist\nmenu File|Send\nkey ^Q\n')
        self.assertIn('FSHEET.PRG', out)
        self.assertIn('2026-12-23,14:00,15:30,Dentist,High Street 4,Health,\n', self.get('CLIPBRD/SCRAP.CSV'))

    def test_started_with_a_file(self):
        self.put('A.ICS', SAMPLE)
        self.run_('expect 6 entries were added\nkey Return\nexpect Dentist\nkey ^Q\n', 'A.ICS')

    def test_script(self):
        self.run_('rexx 0 VERSION\nresult =FCal\nrexx 0 ADD TODAY 14:30 45 Tea with Bob\nresult =1\nexpect 14:30-15:15 Tea with Bob\nrexx 0 ADD 24.12.2026 - 3 Holidays\nrexx 0 LIST TODAY 2026-12-25\nresult 1 2026-12-23 14:30-15:15 Tea with Bob\nresult 2 2026-12-25 - Holidays\n'
                  'rexx 10 ADD never 14:00 1 X\nrexx 10 ADD TODAY late 1 X\nrexx 0 SETEVENT 1 WHERE The caf\nrexx 0 SETEVENT 1 AGAIN WEEKLY\nrexx 10 SETEVENT 1 AGAIN SOMETIMES\nrexx 0 GETEVENT 1\nresult The caf\nresult 45\nrexx 0 FIND tea\nresult 1 2026-12-23\n'
                  'rexx 0 ADDTASK - Water the plants\nrexx 0 TASKS\nresult 3 - Water the plants\nrexx 0 DONE 3\nrexx 0 TASKS\nresult =\nrexx 0 DELETE 1\nrexx 10 GETEVENT 9\nrexx 0 SHOW 2027-02-14\nexpect February 2027\nrexx 0 VIEW WEEK\nexpect Week 6\nshot a.ppm\nrexx 0 QUIT\n', EMU_REXX=1)
        self.assertNotIn('Tea', self.get('FCAL.ICS'))


if __name__ == '__main__':
    subprocess.run(['cc', '-O2', '-w', '-o', EMU, *glob.glob(SPASM + '/tests/emu/*.c'), '-lm'], check=True)
    names = [a if '.' in a else 'Tests.' + a for a in sys.argv[3:]]
    del sys.argv[1:]
    try:
        r = unittest.TextTestRunner(verbosity=1).run(unittest.defaultTestLoader.loadTestsFromNames(names or ['Tests'], sys.modules['__main__']))
    finally:
        shutil.rmtree(WORK, True)
    sys.exit(not r.wasSuccessful())
