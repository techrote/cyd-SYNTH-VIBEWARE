import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from multi_serial_capture import START, compare, parse


def fixture(nodes, fallback=False):
    rows = [START]
    total = 0
    for seed in range(1, 61):
        remote = 0 if not nodes or (fallback and seed > 30) else 2
        total += remote
        rows.append(f"batch seed={seed} nodes={nodes} elapsed_us={seed*100} "
                    f"verify_local_us={seed*200} remote={remote} local={2-remote} "
                    f"match=1 grid={seed:08x}")
    rows.append(f"configured=1 nodes={nodes} active=0 running=0 batches=60 "
                f"remote={total} local={120-total} heap=50000 min_heap=40000 "
                "tx_busy=0 tx_fail=0 rx_drop=0 rx_reject=0")
    rows.append("tx_diag schema=1 outstanding=0 age_us=0 queued_mask=0")
    return ("\n".join(rows)+"\n").encode()


class CaptureTest(unittest.TestCase):
    def test_comparison(self):
        result = compare([(a, fixture(n, a == "mixed-outage")) for a, n in
                          (("local", 0), ("s3", 1), ("c3", 1), ("mixed", 2),
                           ("mixed-outage", 2))], "a"*64, "test")
        runs = result["runs"]
        self.assertEqual(runs["local"]["elapsed_us"],
                         dict(p50=3000, p95=5700, p99=6000, max=6000, sum=183000))
        self.assertEqual(runs["s3"]["remote_cohorts"], 120)
        self.assertEqual(runs["mixed-outage"]["remote_cohorts"], 60)
        self.assertEqual(runs["mixed-outage"]["local_cohorts"], 60)

    def test_refusals(self):
        raw = fixture(0)
        for old, new in ((START.encode(), b""), (b"seed=2 ", b"seed=1 "),
                         (b"nodes=0 elapsed", b"nodes=1 elapsed"),
                         (b"remote=0 local=2 match=1", b"remote=1 local=1 match=1"),
                         (b"match=1", b"match=0"), (b"elapsed_us=100 ", b"elapsed_us=-1 "),
                         (b"grid=00000001", b"grid=xyz"), (b"batches=60", b"batches=59"),
                         (b"running=0", b"running=1"), (b"min_heap=40000", b"min_heap=60000")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                parse(raw.replace(old, new, 1), "local")
        for broken in (raw+raw, raw.split(b"configured=")[0], raw+b"\xff"):
            with self.assertRaises(ValueError):
                parse(broken, "local")
        with self.assertRaises(ValueError):
            compare([("local", raw), ("s3", fixture(1).replace(b"grid=00000001", b"grid=ffffffff"))],
                    "a"*64, "test")
        with self.assertRaises(ValueError):
            compare([("s3", fixture(1))], "a"*64, "test")

    def test_cli_no_overwrite(self):
        with tempfile.TemporaryDirectory(prefix="multi capture ") as d:
            p = Path(d)
            (p/"local.log").write_bytes(fixture(0)+b"private unrelated line\n")
            (p/"mixed.log").write_bytes(fixture(2))
            out = p/"out.json"
            cmd = [sys.executable, str(Path(__file__).with_name("multi_serial_capture.py")),
                   "--capture", "local", str(p/"local.log"), "--capture", "mixed", str(p/"mixed.log"),
                   "--firmware-sha256", "a"*64, "--board", "test", "--out", str(out)]
            subprocess.run(cmd, check=True, capture_output=True)
            original = out.read_bytes()
            self.assertTrue(json.loads(original)["matched_grid_digests"])
            self.assertNotIn(b"private unrelated", original)
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 2)
            self.assertEqual(original, out.read_bytes())
            out.unlink()
            (p/"mixed.log").write_bytes(fixture(2).replace(b"match=1", b"match=0", 1))
            self.assertEqual(subprocess.run(cmd, capture_output=True).returncode, 2)
            self.assertFalse(out.exists())


if __name__ == "__main__":
    unittest.main()
