import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from tx_diag_capture import parse


def line(busy=0, age=0, mask=0):
    return f'tx_diag schema=1 outstanding={busy} age_us={age} queued_mask={mask}'


class Tests(unittest.TestCase):
    def test_samples(self):
        report = parse('\n'.join(['configured=1 nodes=2', line(), line(1, 0, 3),
                                  line(1, 3000000, 2), line(1, 2**40, 0), line()]))
        self.assertEqual(report['outstanding_samples'], 3)
        self.assertEqual(report['queued_samples'], 2)
        self.assertEqual(report['max_observed_age_us'], 2**40)
        self.assertEqual([s['line'] for s in report['samples']], [2, 3, 4, 5, 6])

    def test_invalid(self):
        for bad in ['', 'legacy status', line(0, 1), line(2), line(1, -1), line(1, 2**63),
                    line(1, 0, 4), line().replace('schema=1', 'schema=2'),
                    line()+' extra=1', 'tx_diag', line(1, 0, 0).replace('age_us=0', 'age_us=0 age_us=0')]:
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                parse(bad)
        with self.assertRaises(ValueError):
            parse(line()+'\n'+line(0, 9))

    def test_cli(self):
        with tempfile.TemporaryDirectory(prefix='tx capture ') as tmp:
            root = Path(tmp)
            log, out = root/'raw.log', root/'result.json'
            log.write_bytes(('unrelated private text\r\n'+line(1, 17, 2)+'\r\n').encode())
            cmd = [sys.executable, str(Path(__file__).with_name('tx_diag_capture.py')), str(log),
                   '--out', str(out), '--firmware-sha256', 'A'*64]
            subprocess.run(cmd, check=True)
            raw = out.read_bytes()
            report = json.loads(raw)
            self.assertEqual(report['log_sha256'], hashlib.sha256(log.read_bytes()).hexdigest())
            self.assertEqual(report['firmware_sha256'], 'a'*64)
            self.assertNotIn(b'unrelated private text', raw)
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 2)
            self.assertEqual(out.read_bytes(), raw)
            out.unlink()
            log.write_bytes(b'tx_diag\xff')
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 2)
            self.assertFalse(out.exists())

    def test_existing_capture_compatibility(self):
        from bench_capture import parse as bench_parse, compare as bench_compare
        from bench_capture_test import fixture
        from transport_capture import read_jobs, compare as transport_compare
        bench = fixture()+"\n"+fixture(2)
        job = 'job seed=1 mode=remote elapsed_us=42 verify_local_us=30 match=1 grid=12345678'
        # Real status is suppressed during timed bench; samples are outside runs.
        mixed = line()+'\n'+bench+'\n'+line(1, 200, 2)
        self.assertEqual(bench_parse(mixed), bench_parse(bench))
        self.assertEqual(bench_compare(bench_parse(mixed)), bench_compare(bench_parse(bench)))
        self.assertEqual(read_jobs(line()+'\n'+job+'\n'+line(1, 20), 1), read_jobs(job, 1))
        local = job.replace('mode=remote', 'mode=local')
        clean = [('local', local), ('remote', job)]
        decorated = [(label, line()+'\n'+body+'\n'+line(1, 20)) for label, body in clean]
        self.assertEqual(transport_compare(decorated, 1), transport_compare(clean, 1))
        self.assertEqual(parse(mixed)['outstanding_samples'], 1)


if __name__ == '__main__':
    unittest.main()
