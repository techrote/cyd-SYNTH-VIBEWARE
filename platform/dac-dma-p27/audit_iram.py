#!/usr/bin/env python3
"""Classic ESP32 link-only direct-edge/literal screen; not a cache-off proof."""
import re
import sys
from pathlib import Path

functions = {}
current = None
for line in Path(sys.argv[1]).read_text().splitlines():
    m = re.match(r'^([0-9a-f]+) <([^>]+)>:$', line)
    if m:
        current = int(m[1], 16)
        functions[current] = (m[2], [])
    elif current is not None:
        m = re.match(r'^\s*([0-9a-f]+):\s+[0-9a-f]+\s+([\w.]+)\s*(.*)$', line)
        if m:
            functions[current][1].append((int(m[1], 16), m[2], m[3]))

roots = ('IdfBridge4done', 'IdfBridge7stopped', 'dac_continuous_write_asynchronously', 's_dac_default_intr_handler')
starts = {a for a, (name, _) in functions.items() if any(r in name for r in roots)}
missing = [r for r in roots if not any(r in functions[a][0] for a in starts)]

def flash(a):
    return 0x400d0000 <= a < 0x40400000 or 0x3f400000 <= a < 0x3f800000

bad = set()
unresolved = set()
seen = set()
work = list(starts)
for a in starts:
    if not 0x40080000 <= a < 0x400a0000:
        bad.add(f'root outside IRAM: {a:08x} {functions[a][0]}')
while work:
    a = work.pop()
    if a in seen:
        continue
    seen.add(a)
    name, instructions = functions[a]
    for pc, op, args in instructions:
        where = f'{pc:08x} {name}: {op} {args}'
        if op.startswith('callx') or op == 'jx':
            unresolved.add(where)
            continue
        if op.startswith('call') or op == 'j' or op == 'l32r':
            addresses = [int(x, 16) for x in re.findall(r'(?<![\w])([0-9a-f]{8})(?![\w])', args)]
            if any(flash(x) for x in addresses):
                bad.add(where)
            if op.startswith('call') or op == 'j':
                for x in addresses[:1]:
                    if x in functions and x != a:
                        work.append(x)
                    elif op.startswith('call') and x not in functions:
                        unresolved.add(where)
print('roots:', ', '.join(f'{a:08x} {functions[a][0]}' for a in sorted(starts)))
print(f'visited={len(seen)} direct_flash_or_noniram_root={len(bad)} unresolved_indirect_or_external={len(unresolved)}')
for entry in sorted(bad):
    print('FAIL', entry)
for entry in sorted(unresolved):
    print('REVIEW', entry)
for entry in missing:
    print('FAIL missing root', entry)
print('Scope: static direct edges/literals only; indirect targets, dynamic data, ROM and timing require review.')
sys.exit(bool(bad or missing))
