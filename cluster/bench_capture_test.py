import csv
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from bench_capture import parse,compare,hist_summary,HISTOGRAMS

def fixture(nodes=0, bad=False, audio=0):
    rows=[f"bench begin schema=2 nodes={nodes} remote={int(nodes>0)} audio={audio} count=64 steps=64 particles=1024"]
    rows += [f"bench sample seed={i} us={i*2} grid={i+int(bad):08x} remote={nodes}" for i in range(1,65)]
    for n in sorted(HISTOGRAMS):
        rows.append(f"bench hist name={n} counts="+",".join(["64"]+["0"]*23))
    for slot in range(nodes):
        rows.append(f"bench peer slot={slot} sent=64 retry=0 remote=64 local=0 busy=0")
    rows.append("bench end reason=complete count=64 elapsed_us=16000000 frames=100 audio_blocks=0 audio_errors=0 heap_min_sample=10000 tx_fail=0 rx_drop=0 rx_reject=0")
    return "\n".join(rows)

class CaptureTests(unittest.TestCase):
    def test_matched(self):
        runs=parse(fixture()+"\n"+fixture(2))
        self.assertEqual(runs[1]["remote_cohorts"],128)
        self.assertEqual(runs[0]["batch_us"]["p95"],122)
        self.assertTrue(all(x["digest_match"] for x in compare(runs)))
    def test_bad(self):
        self.assertFalse(compare(parse(fixture()+"\n"+fixture(2,True)))[1]["digest_match"])
        self.assertIsNone(compare(parse(fixture(2)))[0]["digest_match"])
        self.assertIsNone(compare(parse(fixture()+"\n"+fixture(1,audio=1)))[1]["digest_match"])
    def test_truncated(self):
        with self.assertRaises(ValueError): parse(fixture().rsplit("\n",1)[0])
        with self.assertRaises(ValueError): parse(fixture().replace("seed=2 ","seed=1 "))
        with self.assertRaises(ValueError): parse(fixture().replace("count=64 elapsed","count=63 elapsed"))
        with self.assertRaises(ValueError): parse(fixture().replace("name=loop","name=control"))
    def test_bounds(self):
        self.assertEqual(hist_summary([0]*23+[1])["p95_upper_us"],None)
        self.assertEqual(hist_summary([0,1]+[0]*22)["p50_upper_us"],2)

class CaptureCliTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="bench capture ")
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.log = self.root / "raw.log"
        self.log.write_text(fixture()+"\n"+fixture(2), encoding="utf-8")

    def run_capture(self, output):
        cmd = [sys.executable, str(Path(__file__).with_name("bench_capture.py")),
               str(self.log), "--output", str(output), "--firmware-sha256", "a"*64,
               "--board", "test"]
        return subprocess.run(cmd, capture_output=True)

    def test_fresh_pair_and_retry(self):
        out = self.root / "result.json"
        self.assertEqual(self.run_capture(out).returncode, 0)
        companion = out.with_suffix(".csv")
        saved = [p.read_bytes() for p in (out, companion)]
        self.assertTrue(all(r["digest_match"] for r in json.loads(saved[0])["comparison"]))
        with companion.open(newline="", encoding="utf-8") as fp:
            self.assertEqual(len(list(csv.DictReader(fp))), 128)
        self.assertEqual(self.run_capture(out).returncode, 2)
        self.assertEqual([p.read_bytes() for p in (out, companion)], saved)

    def test_either_existing_output_preserves_evidence(self):
        out = self.root / "result.json"
        companion = out.with_suffix(".csv")
        for existing, absent in ((out, companion), (companion, out)):
            with self.subTest(existing=existing):
                existing.write_bytes(b"previous evidence\n")
                self.assertEqual(self.run_capture(out).returncode, 2)
                self.assertEqual(existing.read_bytes(), b"previous evidence\n")
                self.assertFalse(absent.exists())
                existing.unlink()

    def test_raw_log_aliases_and_same_output(self):
        original = self.log.read_bytes()
        self.assertEqual(self.run_capture(self.log).returncode, 2)
        self.assertEqual(self.log.read_bytes(), original)
        self.assertFalse(self.log.with_suffix(".csv").exists())
        csv_log = self.root / "raw.csv"
        self.log.rename(csv_log)
        self.log = csv_log
        json_out = self.root / "raw.json"
        self.assertEqual(self.run_capture(json_out).returncode, 2)
        self.assertEqual(csv_log.read_bytes(), original)
        self.assertFalse(json_out.exists())
        same = self.root / "same.csv"
        self.assertEqual(self.run_capture(same).returncode, 2)
        self.assertFalse(same.exists())

    def test_adverse_comparison_retains_pair(self):
        self.log.write_text(fixture()+"\n"+fixture(2, True), encoding="utf-8")
        out = self.root / "adverse.json"
        self.assertEqual(self.run_capture(out).returncode, 2)
        self.assertFalse(json.loads(out.read_bytes())["comparison"][1]["digest_match"])
        self.assertTrue(out.with_suffix(".csv").is_file())


if __name__=="__main__":
    unittest.main()
