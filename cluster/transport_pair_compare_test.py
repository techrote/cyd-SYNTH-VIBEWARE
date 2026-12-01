import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from transport_pair_compare import compare


def log(times, modes=None):
    modes = modes or ["local"] * len(times)
    return "\n".join(f"job seed={i} mode={mode} elapsed_us={t} verify_local_us=99 match=1 grid={i:08x}"
                     for i, (t, mode) in enumerate(zip(times, modes), 1)).encode()


def fixture():
    return {"local": log([100, 100, 100, 100]), "radio-local": log([100, 120, 120, 120]),
            "s3": log([999, 60, 500, 120], ["remote", "remote", "local", "remote"]),
            "c3": log([100, 130, 130, 130])}


class PairTests(unittest.TestCase):
    def test_mixed_and_warmup(self):
        data = fixture()
        r = compare(data, 4, 1)
        s = r["node_vs_radio_local"]["s3"]
        self.assertEqual(s["all"]["delta_us"], {"count": 3, "p50": 0, "p95": 380, "p99": 380, "max": 380})
        self.assertEqual((s["all"]["faster"], s["all"]["equal"], s["all"]["slower"]), (1, 1, 1))
        self.assertEqual(s["remote"]["delta_us"]["count"], 2)
        self.assertEqual(s["local_completion"]["delta_us"]["max"], 380)
        self.assertEqual(s["all"]["min_delta_us"], -60)
        self.assertEqual(r["radio_cost_vs_off"]["all"]["delta_us"]["p50"], 20)
        self.assertEqual(r["capture_sha256"]["s3"], hashlib.sha256(data["s3"]).hexdigest())

    def test_no_remote_is_not_a_win(self):
        r = compare(fixture(), 4, 1)["node_vs_radio_local"]["c3"]
        self.assertIsNone(r["remote"]["delta_us"])
        self.assertEqual(r["all"]["slower"], 3)

    def test_reject_invalid(self):
        for arm, replacement in (("local", log([100]*4, ["remote"]+ ["local"]*3)),
                                 ("radio-local", log([100]*4, ["remote"]+ ["local"]*3)),
                                 ("s3", log([100]*3)),
                                 ("c3", fixture()["c3"].replace(b"00000001", b"00000009")),
                                 ("s3", fixture()["s3"].replace(b"match=1", b"match=0"))):
            with self.subTest(arm=arm), self.assertRaises(ValueError):
                compare({**fixture(), arm: replacement}, 4, 1)
        with self.assertRaises(ValueError):
            compare(fixture(), 4, 4)
        with self.assertRaises(ValueError):
            compare({"local": fixture()["local"]}, 4, 1)

    def test_duplicate_raw_capture(self):
        for a, b in (("local", "radio-local"), ("local", "c3"), ("s3", "c3")):
            data = fixture()
            data[b] = data[a]
            with self.subTest(a=a, b=b), self.assertRaisesRegex(ValueError, "duplicate raw capture"):
                compare(data, 4, 1)

    def test_cli_duplicate_distinct_paths(self):
        script = Path(__file__).with_name("transport_pair_compare.py")
        with tempfile.TemporaryDirectory(prefix="duplicate capture ") as tmp:
            root = Path(tmp)
            data = fixture()
            data["c3"] = data["local"]
            out = root / "out.json"
            args = [sys.executable, str(script), "--count", "4", "--out", str(out)]
            for label, raw in data.items():
                path = root / (label + ".txt")
                path.write_bytes(raw)
                args.append(f"{label}={path}")
            result = subprocess.run(args, capture_output=True)
            self.assertEqual(result.returncode, 2)
            self.assertIn(b"duplicate raw capture", result.stderr)
            self.assertFalse(out.exists())
            self.assertEqual((root / "local.txt").read_bytes(), data["local"])

    def test_cli_and_custody(self):
        script = Path(__file__).with_name("transport_pair_compare.py")
        with tempfile.TemporaryDirectory(prefix="paired capture ") as tmp:
            root = Path(tmp)
            args = [sys.executable, str(script), "--count", "4", "--warmup", "1", "--out", str(root / "out.json")]
            for label, data in fixture().items():
                p = root / (label + ".txt")
                p.write_bytes(data)
                args.append(f"{label}={p}")
            first = subprocess.run(args, capture_output=True)
            self.assertEqual(first.returncode, 0, first.stderr)
            report = (root / "out.json").read_bytes()
            self.assertEqual(json.loads(report)["count"], 4)
            self.assertEqual(subprocess.run(args, capture_output=True).returncode, 2)
            self.assertEqual((root / "out.json").read_bytes(), report)
            args[7] = str(root / "new.json")
            args[-1] = f"c3={root / 'local.txt'}"
            self.assertEqual(subprocess.run(args, capture_output=True).returncode, 2)
            self.assertFalse((root / "new.json").exists())


if __name__ == "__main__":
    unittest.main()
