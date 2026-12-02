#!/usr/bin/env python3
"""Supplemental evidence only; never converts REVIEW into cache-safety PASS."""
import hashlib
import json
import re
import sys
import zipfile
from pathlib import Path

PIN = '4227a62f01aed1299839449766530e51a1bc977c3397d2550e004b83bdf82f98'
HEAD = 'b56e6b320e34bfed6df4917c14b197fa6b8ba013'
INS = re.compile(r'^\s*([0-9a-f]+):\s+([0-9a-f]+)\s+([\w.]+)\s*(.*)$')
FUNC = re.compile(r'^([0-9a-f]+) <([^>]+)>:$')
ADDR = re.compile(r'\b([0-9a-f]{8})\b')


def classify(disassembly, audit, symbols):
    funcs = {}
    current = None
    for line in disassembly.splitlines():
        m = FUNC.match(line)
        if m:
            current = []
            funcs.setdefault(m[2], []).append(current)
        elif current is not None and (m := INS.match(line)):
            pc, raw, op, args = m.groups()
            current.append((int(pc, 16), len(raw)//2, op, args))
    absolute = {}
    for line in symbols.splitlines():
        m = re.fullmatch(r'([0-9a-f]{8})(?:\s+[0-9a-f]+)?\s+A\s+(\S+)', line)
        if m:
            absolute.setdefault(int(m[1], 16), set()).add(m[2])
    rows = []
    for line in audit.splitlines():
        if not line.startswith('REVIEW '):
            continue
        m = re.fullmatch(r'REVIEW ([0-9a-f]{8}) (.*?): ([\w.]+) (.*)', line)
        if not m:
            raise ValueError('unparsed review: ' + line)
        pc, name, op, args = m.groups()
        pc = int(pc, 16)
        matches = [(ins, i) for ins in funcs[name] for i, x in enumerate(ins) if x[0] == pc and x[2:] == (op, args)]
        if len(matches) != 1:
            raise ValueError('missing/ambiguous instruction: ' + line)
        ins, i = matches[0]
        targets = {int(a, 16) for _, _, o, s in ins if o.startswith('b') or o == 'j' for a in ADDR.findall(s)}
        overlaps = sorted(t for t in targets for p, n, _, _ in ins if p < t < p+n)
        row = {'pc': f'{pc:08x}', 'function': name, 'instruction': op+' '+args,
               'disposition': 'UNRESOLVED', 'classification': 'runtime-or-unclassified'}
        if overlaps:
            row['interior_branch_targets'] = [f'{t:08x}' for t in sorted(set(overlaps))]
        if i and op.startswith('callx') and pc not in targets:
            p, n, prev, operand = ins[i-1]
            literal = re.fullmatch(r'(a\d+), ([0-9a-f]{8}) <[^>]+> \(([0-9a-f]{8}) <([^>]+)>\)', operand)
            if p+n == pc and prev == 'l32r' and literal:
                reg, pool, dest, symbol = literal.groups()
                if reg == args and 0x40080000 <= int(pool,16) < 0x400a0000 and symbol in absolute.get(int(dest,16), set()):
                    row.update(classification='adjacent-absolute-symbol-candidate', literal_pool=pool, candidate_address=dest, candidate_symbol=symbol)
        if overlaps and row['classification'] == 'runtime-or-unclassified' and not op.startswith('callx'):
            row['classification'] = 'decode-alignment-review'
        rows.append(row)
    if len({r['pc'] for r in rows}) != len(rows):
        raise ValueError('duplicate review PC')
    return rows


def main(path):
    data = Path(path).read_bytes()
    if hashlib.sha256(data).hexdigest() != PIN:
        raise ValueError('wrong archive identity')
    with zipfile.ZipFile(path) as z:
        if z.read('platform.txt').decode().splitlines()[0] != HEAD:
            raise ValueError('wrong source head')
        rows = classify(*(z.read(n).decode() for n in ('disassembly.txt','iram-audit.txt','symbols.txt')))
    if len(rows) != 11:
        raise ValueError('wrong review count')
    print(json.dumps({'head': HEAD, 'archive_sha256': PIN, 'rows': rows, 'cache_safety': 'BLOCKED'}, indent=2))


if __name__ == '__main__':
    main(sys.argv[1])
