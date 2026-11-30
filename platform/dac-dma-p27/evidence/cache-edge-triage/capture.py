#!/usr/bin/env python3
"""Bounded diagnostic slices only; never a cache-safety acceptance decision."""
import argparse
import hashlib
import json
import re
import struct
import subprocess
import tempfile
from pathlib import Path
from triage import classify


def sha(data):
    return hashlib.sha256(data).hexdigest()


class Elf:
    def __init__(self, data):
        self.data = data
        if len(data) < 52 or data[:7] != b'\x7fELF\x01\x01\x01':
            raise ValueError('not ELF32 little endian')
        h = struct.unpack_from('<16sHHIIIIIHHHHHH', data)
        if h[1:4] != (2, 94, 1) or h[8] != 52 or h[11] != 40:
            raise ValueError('not classic Xtensa executable section format')
        off, count = h[6], h[12]
        if not count or off < 52 or off + count * 40 > len(data):
            raise ValueError('invalid section table')
        self.sections = []
        for i in range(count):
            _, typ, flags, addr, pos, size, *_ = struct.unpack_from('<10I', data, off + i * 40)
            if typ == 1 and flags & 2 and size:
                if pos + size > len(data) or addr + size > 2**32:
                    raise ValueError('invalid allocated section')
                self.sections.append((addr, pos, size, flags))

    def read(self, pc, count, executable):
        matches = [(a, p, n, f) for a, p, n, f in self.sections if a <= pc < a+n]
        if len(matches) != 1:
            raise ValueError('unmapped or ambiguous address: %08x' % pc)
        a, p, n, f = matches[0]
        if executable and not f & 4:
            raise ValueError('nonexecutable entry')
        if pc + count > a+n:
            if not executable:
                raise ValueError('truncated literal')
            count = a+n-pc
        return self.data[p+pc-a:p+pc-a+count]


def requests(rows):
    entries, literals = set(), set()
    for row in rows:
        if row['disposition'] != 'UNRESOLVED':
            raise ValueError('unexpected disposition')
        entries.add(int(row['pc'], 16))
        entries.update(int(p, 16) for p in row.get('interior_branch_targets', []))
        if 'literal_pool' in row:
            literals.add(int(row['literal_pool'], 16))
    if not entries or len(entries)+len(literals) > 64:
        raise ValueError('empty or oversized capture request')
    return sorted(entries), sorted(literals)


def decode(tool, pc, raw, machine='xtensa'):
    # A raw slice starts exactly at the requested PC, not a preceding ELF symbol.
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / 'slice.bin'
        path.write_bytes(raw)
        result = subprocess.run([tool, '-D', '-b', 'binary', '-m', machine,
                                 '--endian=little', '--adjust-vma=0x%x' % pc, str(path)],
                                check=True, capture_output=True, text=True, timeout=10)
        lines = [line.strip() for line in result.stdout.splitlines()
                 if re.match(r'^\s*[0-9a-f]+:', line)]
        if not lines or int(lines[0].split(':')[0], 16) != pc:
            raise ValueError('decoder did not start at requested entry')
        return lines


def capture(elf_data, expected, rows, tool):
    if not re.fullmatch(r'[0-9a-f]{64}', expected) or sha(elf_data) != expected:
        raise ValueError('ELF digest mismatch')
    elf = Elf(elf_data)
    entries, literals = requests(rows)
    result = {'elf_sha256': expected, 'cache_safety': 'BLOCKED', 'rows': rows,
              'decoder': subprocess.run([tool, '--version'], check=True, capture_output=True,
                                        text=True, timeout=10).stdout.splitlines()[0],
              'entries': [], 'literals': []}
    for pc in entries:
        raw = elf.read(pc, 24, True)
        result['entries'].append({'pc': '%08x' % pc, 'bytes': raw.hex(),
                                  'decode': decode(tool, pc, raw)})
    for pc in literals:
        raw = elf.read(pc, 4, False)
        result['literals'].append({'pc': '%08x' % pc, 'bytes': raw.hex(),
                                   'word_le': '%08x' % int.from_bytes(raw, 'little')})
    return result


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('elf', type=Path)
    p.add_argument('receipts', type=Path)
    p.add_argument('--objdump', default='xtensa-esp32-elf-objdump')
    a = p.parse_args()
    files = [a.receipts / n for n in ('disassembly.txt', 'iram-audit.txt', 'symbols.txt')]
    data = [f.read_bytes() for f in files]
    rows = classify(*(b.decode() for b in data))
    expected = (a.receipts / 'elf.sha256').read_text().split()[0]
    report = capture(a.elf.read_bytes(), expected, rows, a.objdump)
    report['input_sha256'] = {f.name: sha(b) for f, b in zip(files, data)}
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
