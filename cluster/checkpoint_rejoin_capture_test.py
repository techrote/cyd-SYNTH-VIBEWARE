"""Synthetic meter fixtures; no hardware evidence."""
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import checkpoint_capture as cp
from checkpoint_rejoin_capture import analyse


def fixture(cold=False, digital=False, change=None):
    rows = []
    for i in range(6):
        m = dict.fromkeys(cp.METER, 0)
        m.update(uptime_us=2_000_000*(i+1), heap=100000, min_heap=90000,
                 largest=80000, online=1, enabled=1, rx=[10, 40, 40, 40, 60, 100][i])
        p = dict.fromkeys(cp.PANEL, 0)
        p.update(bytes=30000, local_seq=[10, 30, 50, 90, 100, 130][i],
                 remote_seq=[15, 35, 35, 35, 105, 135][i], saved=[10, 30, 30, 30, 100, 130][i],
                 admitted=[1, 3, 3, 3, 4, 7][i], caught_up=int(i >= 2 and not cold),
                 cold=int(i >= 2 and cold), slices=[2, 2, 40, 80, 90, 90][i], frames=10*(i+1))
        d = dict.fromkeys(cp.DIGITAL, 0)
        d.update(digest='811c9dc5', ticks=48000*(i+1))
        if change:
            change(i, m, p, d)
        for tag, keys, values in [('METER', cp.METER, m), ('PANEL', cp.PANEL, p)] + (
                [('DIGITAL', cp.DIGITAL, d)] if digital else []):
            rows.append('CHECKPOINT_' + tag + '_V1 ' + ' '.join(f'{k}={values[k]}' for k in keys))
    return '\n'.join(rows) + '\n'


class Capture(unittest.TestCase):
    def test_modes(self):
        for digital in (False, True):
            for cold in (False, True):
                r = analyse(fixture(cold, digital), digital)
                self.assertEqual(r['observation'], 'cold_fallback_observed' if cold else 'warm_catchup_observed')
                self.assertEqual(len(r['windows']), 5)
                self.assertEqual(r['loss_caught_up'], int(not cold))
                self.assertEqual(r['loss_cold'], int(cold))

    def test_adverse(self):
        changes = [lambda i,m,p,d: p.update(caught_up=0),
                   lambda i,m,p,d: p.update(caught_up=2) if i>=2 else None,
                   lambda i,m,p,d: p.update(cold=1) if i>=2 else None,
                   lambda i,m,p,d: m.update(rx=m['rx']+1) if i==3 else None,
                   lambda i,m,p,d: p.update(local_seq=50) if i==3 else None,
                   lambda i,m,p,d: p.update(target=35) if i==2 else None,
                   lambda i,m,p,d: p.update(admitted=4,saved=100) if i==5 else None,
                   lambda i,m,p,d: m.update(enabled=0) if i==3 else None,
                   lambda i,m,p,d: p.update(contact=1) if i==2 else None,
                   lambda i,m,p,d: p.update(caught_up=2) if i==5 else None]
        for n, change in enumerate(changes):
            with self.subTest(case=n):
                self.assertEqual(analyse(fixture(change=change))['observation'], 'not_demonstrated')

    def test_malformed(self):
        p = fixture()
        cases = [p+p, '\n'.join(p.splitlines()[:-1]),
                 p.replace('uptime_us=4000000', 'uptime_us=2500000'),
                 p.replace('remote_seq=35', 'remote_seq=1', 1),
                 p.replace('saved=30', 'saved=31', 1),
                 p.replace('rx=40', 'rx=0', 1),
                 p.replace('CHECKPOINT_PANEL_V1', 'CHECKPOINT_WORKER_V1', 1),
                 p.replace('CHECKPOINT_METER_V1 uptime_us=4000000', 'peer configured;\nCHECKPOINT_METER_V1 uptime_us=4000000'),
                 p.replace('CHECKPOINT_METER_V1 uptime_us=4000000', 'M18 checkpoint visual-only\nCHECKPOINT_METER_V1 uptime_us=4000000'),
                 fixture(digital=True)]
        for n, bad in enumerate(cases):
            with self.subTest(case=n), self.assertRaises(ValueError):
                analyse(bad)

    def test_cli(self):
        with tempfile.TemporaryDirectory(prefix='checkpoint rejoin ') as tmp:
            p, out = Path(tmp)/'panel log', Path(tmp)/'result.json'
            p.write_text(fixture(), encoding='utf-8')
            cmd = [sys.executable, str(Path(__file__).with_name('checkpoint_rejoin_capture.py')),
                   '--panel', str(p), '--panel-board', 'CYD', '--panel-sha256', 'a'*64, '--out', str(out)]
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 0)
            before = out.read_bytes()
            self.assertEqual(json.loads(before)['observation'], 'warm_catchup_observed')
            self.assertNotEqual(subprocess.run(cmd, capture_output=True).returncode, 0)
            self.assertEqual(out.read_bytes(), before)
            out.unlink()
            p.write_text(fixture(cold=True), encoding='utf-8')
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 2)
            self.assertEqual(json.loads(out.read_bytes())['observation'], 'cold_fallback_observed')


if __name__ == '__main__':
    unittest.main()
