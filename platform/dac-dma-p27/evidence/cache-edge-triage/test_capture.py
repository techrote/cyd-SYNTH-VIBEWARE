import json
import struct
import unittest
from pathlib import Path
from unittest.mock import patch
from capture import Elf, capture, decode, requests, sha


def fixture():
    # Synthetic section layout, not actual ESP32 instructions or firmware.
    h = struct.pack('<16sHHIIIIIHHHHHH', b'\x7fELF\x01\x01\x01', 2, 94, 1,
                    0, 0, 52, 0, 52, 0, 0, 40, 3, 0)
    return (h + bytes(40) + struct.pack('<10I', 0, 1, 6, 0x40081000, 172, 32, 0, 0, 1, 0)
            + struct.pack('<10I', 0, 1, 2, 0x40082000, 204, 4, 0, 0, 1, 0)
            + bytes(range(32)) + b'\xc8\xc2\x00\x40')


ROWS = [{'pc': '40081003', 'interior_branch_targets': ['40081001'],
         'literal_pool': '40082000', 'disposition': 'UNRESOLVED'}]


class Tests(unittest.TestCase):
    def test_real_baseline_request_set(self):
        rows = json.loads(Path('baseline-triage.json').read_text())['rows']
        entries, literals = requests(rows)
        self.assertEqual((len(entries), len(literals)), (19, 4))
        self.assertIn(0x400844a0, entries)
        self.assertIn(0x400844a2, entries)

    def test_raw_slices(self):
        e = Elf(fixture())
        self.assertEqual(e.read(0x40081001, 24, True), bytes(range(1, 25)))
        self.assertEqual(e.read(0x4008101f, 24, True), b'\x1f')
        self.assertEqual(e.read(0x40082000, 4, False), b'\xc8\xc2\x00\x40')

    def test_refusals(self):
        data = fixture()
        for bad in (data[:50], data[:-1], data[:18]+b'\x3e\x00'+data[20:]):
            with self.assertRaises(ValueError): Elf(bad)
        for args in ((0x40082000, 4, True), (0x40082001, 4, False), (0, 4, False)):
            with self.assertRaises(ValueError): Elf(data).read(*args)
        with self.assertRaises(ValueError): capture(data, '0'*64, ROWS, 'missing')
        for rows in ([], [{'pc': '40081000', 'disposition': 'PASS'}],
                     [{'pc': '%08x' % i, 'disposition': 'UNRESOLVED'} for i in range(65)]):
            with self.assertRaises(ValueError): requests(rows)

    def test_capture_model(self):
        data = fixture()
        with patch('capture.decode', return_value=['model only']) as decoder:
            r = capture(data, sha(data), ROWS, 'objdump')
        self.assertEqual([c.args[1] for c in decoder.call_args_list], [0x40081001, 0x40081003])
        self.assertEqual(r['literals'][0]['word_le'], '4000c2c8')
        self.assertEqual(r['cache_safety'], 'BLOCKED')
        self.assertEqual(r['rows'], ROWS)

    def test_real_host_decoder_entry(self):
        # Actual GNU binutils x86 raw decode; not a Xtensa execution claim.
        self.assertIn('nop', decode('objdump', 0x400844a0, b'\x90\xc3', 'i386')[0])
        self.assertIn('ret', decode('objdump', 0x400844a1, b'\xc3', 'i386')[0])


if __name__ == '__main__':
    unittest.main()
