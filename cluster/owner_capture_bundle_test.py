import io
from pathlib import Path
import tempfile
import unittest
import warnings
import zipfile

from owner_capture_bundle import build, git_blob, verify, MANIFEST, PINS


class BundleTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="owner bundle ")
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.source = self.root / "raw source"
        self.source.mkdir()
        self.files = {"a.py": b"print('a')\n", "guide.md": b"guide\n"}
        self.pins = {n: git_blob(d) for n, d in self.files.items()}
        for n, d in self.files.items():
            (self.source / n).write_bytes(d)

    def make(self):
        out = self.root / "one.zip"
        build(self.source, out, self.pins)
        return out.read_bytes()

    def rewrite(self, raw, drop=None, change=None, extra=None):
        buf = io.BytesIO()
        with zipfile.ZipFile(io.BytesIO(raw)) as src, zipfile.ZipFile(buf, "w") as dst:
            for info in src.infolist():
                if info.filename != drop:
                    dst.writestr(info, change[1] if change and info.filename == change[0] else src.read(info))
            if extra:
                with warnings.catch_warnings():
                    warnings.simplefilter("ignore", UserWarning)
                    dst.writestr(extra, b"extra")
        return buf.getvalue()

    def test_deterministic_and_extract(self):
        raw = self.make()
        out = self.root / "two.zip"
        build(self.source, out, self.pins)
        self.assertEqual(raw, out.read_bytes())
        self.assertEqual(set(verify(raw, self.pins)["files"]), set(self.pins))
        with zipfile.ZipFile(io.BytesIO(raw)) as z:
            z.extractall(self.root / "extracted bundle")
        for name, data in self.files.items():
            self.assertEqual((self.root / "extracted bundle" / name).read_bytes(), data)
        with self.assertRaises(FileExistsError):
            build(self.source, out, self.pins)
        self.assertEqual(raw, out.read_bytes())

    def test_invalid_source(self):
        for data in (b"print('a')\r\n", b"modified\n"):
            (self.source / "a.py").write_bytes(data)
            out = self.root / "bad.zip"
            with self.assertRaises(ValueError):
                build(self.source, out, self.pins)
            self.assertFalse(out.exists())
        (self.source / "a.py").unlink()
        with self.assertRaises(ValueError):
            build(self.source, self.root / "missing.zip", self.pins)

    def test_invalid_archive(self):
        raw = self.make()
        for kwargs in ({"drop": "a.py"}, {"extra": "a.py"}, {"extra": "../escape"},
                       {"extra": "unexpected.py"}, {"change": ("a.py", b"changed")},
                       {"change": (MANIFEST, b"{}")}, {"drop": MANIFEST}):
            with self.subTest(kwargs=kwargs), self.assertRaises(ValueError):
                verify(self.rewrite(raw, **kwargs), self.pins)
        with self.assertRaises(zipfile.BadZipFile):
            verify(raw[:20], self.pins)

    def test_fixed_inventory(self):
        self.assertEqual(len(PINS), 26)
        self.assertEqual(sum(n.endswith("_test.py") for n in PINS), 10)
        self.assertTrue(all(len(h) == 40 for h in PINS.values()))


if __name__ == "__main__":
    unittest.main()
