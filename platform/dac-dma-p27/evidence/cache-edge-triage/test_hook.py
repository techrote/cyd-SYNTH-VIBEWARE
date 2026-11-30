"""Host-only integration controls; fake target decoder, no Xtensa claim."""
import json
import subprocess
import tempfile
import unittest
from pathlib import Path
from capture import sha
from test_capture import fixture

HOOK = Path(__file__).resolve().with_name('capture_hook.sh')


class HookTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix='p27 capture ')
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.receipts = self.root / 'receipts'
        self.receipts.mkdir()
        self.elf = self.root / 'linked.elf'
        self.elf.write_bytes(fixture())
        (self.receipts / 'elf.sha256').write_text(sha(fixture()) + '  linked.elf\n')
        (self.receipts / 'disassembly.txt').write_text(
            '40081000 <test>:\n 40081003: 000000 callx8 a9\n')
        (self.receipts / 'iram-audit.txt').write_text('REVIEW 40081003 test: callx8 a9\n')
        (self.receipts / 'symbols.txt').write_text('')
        self.decoder = self.root / 'model-objdump'
        self.decoder.write_text('#!/bin/sh\nif [ "$1" = --version ]; then echo model-decoder; exit 0; fi\nprintf "40081003: 000000 model-only\\n"\n')
        self.decoder.chmod(0o755)
        self.out = self.receipts / 'alternate-entry.json'

    def invoke(self):
        return subprocess.run(['bash', str(HOOK), str(self.elf), str(self.receipts), str(self.decoder)],
                              capture_output=True, text=True, timeout=30)

    def test_success(self):
        p = self.invoke()
        self.assertEqual(p.returncode, 0, p.stderr)
        r = json.loads(self.out.read_text())
        self.assertEqual(r['cache_safety'], 'BLOCKED')
        self.assertEqual(r['rows'][0]['disposition'], 'UNRESOLVED')
        self.assertEqual(r['entries'][0]['pc'], '40081003')
        self.assertEqual(r['decoder'], 'model-decoder')
        self.assertEqual(set(x.name for x in self.receipts.iterdir()),
                         {'elf.sha256', 'disassembly.txt', 'iram-audit.txt', 'symbols.txt', 'alternate-entry.json'})

    def test_wrong_elf_digest(self):
        (self.receipts / 'elf.sha256').write_text('0' * 64)
        self.assertNotEqual(self.invoke().returncode, 0)
        self.assertFalse(self.out.exists())

    def test_decoder_failure(self):
        self.decoder.write_text('#!/bin/sh\nexit 7\n')
        self.assertNotEqual(self.invoke().returncode, 0)
        self.assertFalse(self.out.exists())

    def test_wrong_entry(self):
        self.decoder.write_text('#!/bin/sh\nif [ "$1" = --version ]; then echo model; exit 0; fi\necho "40081002: 000000 wrong-entry"\n')
        self.assertNotEqual(self.invoke().returncode, 0)
        self.assertFalse(self.out.exists())

    def test_existing_receipt_refused(self):
        self.out.write_text('previous')
        self.assertNotEqual(self.invoke().returncode, 0)
        self.assertEqual(self.out.read_text(), 'previous')


if __name__ == '__main__':
    unittest.main()
