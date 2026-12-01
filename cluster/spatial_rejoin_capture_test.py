"""Synthetic phase witnesses only; no device or network evidence."""
import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from spatial_capture import METER, PANEL, SLICE
from spatial_rejoin_capture import campaign


def fixture(reaction=True):
    # Before: remote; transition: mixed; settled outage: local; transition:
    # mixed; after: remote. All values cumulative, including gap intervals.
    rows = ['Spatial visual-only variant=1', 'unrelated serial content']
    for i, (steps, rx, local, remote) in enumerate(((0, 10, 0, 4), (0, 20, 0, 9),
            (3, 21, 2, 10), (8, 21, 8, 10), (9, 24, 9, 12), (9, 34, 9, 17))):
        def row(tag, keys, values):
            return tag + ' ' + ' '.join(f'{k}={v}' for k, v in zip(keys, values))
        if reaction:
            rows.append(row('SPATIAL_SLICE_V1', SLICE, (25*steps, 10, 100, 0, 0)))
        rows.append(row('SPATIAL_METER_V1', METER, (1_000_000*(i+1), 100*steps, steps,
                    10*i, 100*i, 20*i, 0, 0, rx, 0, 10000, 9000, 8000, 1, 1)))
        rows.append(row('SPATIAL_PANEL_V1', PANEL, (1000*i, 100*i, local, remote, 0)))
    return '\n'.join(rows) + '\n'


class PhaseTests(unittest.TestCase):
    def test_observed_both_models(self):
        for reaction in (False, True):
            with self.subTest(reaction=reaction):
                r = campaign(fixture(reaction), reaction)
                self.assertEqual(r['observation'], 'observed_pattern')
                self.assertTrue(all(r['checks'].values()))
                self.assertEqual(len(r['windows']), 5)
                self.assertEqual(r['windows']['settled_outage']['delta']['steps'], 5)
                self.assertEqual(r['windows']['settled_outage']['delta']['local_frames'], 6)
                self.assertEqual(r['windows']['after_rejoin']['delta']['remote_frames'], 5)
                self.assertEqual(r['boundaries'][0]['lines'][0], 3)

    def test_adverse_not_demonstrated(self):
        f = fixture(False)
        cases = [
            (f.replace('rx=34 ', 'rx=24 '), 'after_rejoin_remote_rx_and_completed_frame'),
            (f.replace('remote_frames=17 ', 'remote_frames=12 '), 'after_rejoin_remote_rx_and_completed_frame'),
            (f.replace('rx=21 ', 'rx=22 ', 1).replace('rx=21 ', 'rx=23 '), 'outage_no_accepted_rx_or_completed_remote_frame'),
            (f.replace('local_frames=8 ', 'local_frames=2 '), 'outage_local_compute_and_completed_frame'),
            (f.replace('compute_us=800 steps=8 ', 'compute_us=300 steps=3 '), 'outage_local_compute_and_completed_frame'),
            (f.replace('local_frames=8 remote_frames=10 ', 'local_frames=8 remote_frames=11 '), 'outage_no_accepted_rx_or_completed_remote_frame'),
            (f.replace('contact=0', 'contact=1', 1), 'all_boundaries_online_enabled_no_contact'),
            (f.replace('enabled=1', 'enabled=0', 1), 'all_boundaries_online_enabled_no_contact'),
            (f.replace('uptime_us=2000000 ', 'uptime_us=1500000 '), 'all_observation_windows_long_enough'),
            (f.replace('rx=20 ', 'rx=10 '), 'before_remote_rx_and_completed_frame'),
        ]
        for log, check in cases:
            with self.subTest(check=check):
                r = campaign(log, False)
                self.assertEqual(r['observation'], 'not_demonstrated')
                self.assertFalse(r['checks'][check])

    def test_invalid_integrity(self):
        f = fixture(True)
        cases = [f + f, f.rsplit('SPATIAL_PANEL_V1', 1)[0],
                 f.replace('SPATIAL_PANEL_V1', 'SPATIAL_PANEL_V2', 1),
                 f.replace('uptime_us=3000000 ', 'uptime_us=1999999 '),
                 f.replace('rx=21 ', 'rx=1 ', 1),
                 f.replace('min_heap=9000', 'min_heap=8500', 1),
                 f.replace('SPATIAL_SLICE_V1 calls=75 ', 'Spatial visual-only variant=1\nSPATIAL_SLICE_V1 calls=75 '),
                 f.replace('calls=75 ', 'calls=74 '),
                 f.replace('online=1', 'online=2', 1)]
        for i, log in enumerate(cases):
            with self.subTest(i=i), self.assertRaises(ValueError):
                campaign(log, True)
        with self.assertRaises(ValueError):
            campaign(f, False)

    def test_cli_evidence(self):
        with tempfile.TemporaryDirectory(prefix='spatial rejoin ') as tmp:
            root = Path(tmp)
            log, out = root/'panel log.txt', root/'result.json'
            raw = fixture(False).encode()
            log.write_bytes(raw)
            cmd = [sys.executable, str(Path(__file__).with_name('spatial_rejoin_capture.py')),
                   '--model', 'light', '--panel-board', 'CYD', '--panel-sha256', 'a'*64,
                   '--worker-board', 'S3', '--worker-sha256', 'b'*64, '--log', str(log), '--out', str(out)]
            subprocess.run(cmd, check=True, capture_output=True)
            before = out.read_bytes()
            r = json.loads(before)
            self.assertEqual(r['log_sha256'], hashlib.sha256(raw).hexdigest())
            self.assertEqual(r['identities_operator_reported']['worker']['board'], 'S3')
            self.assertNotIn('unrelated serial content', before.decode())
            alias = cmd[:-1] + [str(log)]
            self.assertNotEqual(subprocess.run(alias, capture_output=True).returncode, 0)
            self.assertEqual(log.read_bytes(), raw)
            self.assertNotEqual(subprocess.run(cmd, capture_output=True).returncode, 0)
            self.assertEqual(out.read_bytes(), before)
            out.unlink()
            log.write_bytes(raw.replace(b'rx=34 ', b'rx=24 '))
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 2)
            self.assertEqual(json.loads(out.read_bytes())['observation'], 'not_demonstrated')
            out.unlink()
            log.write_bytes(b'\xff')
            self.assertNotEqual(subprocess.run(cmd, capture_output=True).returncode, 0)
            self.assertFalse(out.exists())


if __name__ == '__main__':
    unittest.main()
