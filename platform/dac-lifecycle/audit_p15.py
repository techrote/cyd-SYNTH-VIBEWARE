"""Audit exact linked P15 callback, not full interrupt-path qualification."""
import argparse
import re
from pathlib import Path


class AuditError(ValueError):
    pass


def require(ok, message):
    if not ok:
        raise AuditError(message)


def symbol(table, name, kind, section):
    rows = [line.split() for line in table.splitlines()
            if line.split() and line.split()[-1] == name]
    require(len(rows) == 1, 'missing/ambiguous symbol: ' + name)
    row = rows[0]
    require(len(row) == 6 and row[2] == kind and row[3] == section,
            'wrong symbol type/section: ' + name)
    start, size = int(row[0], 16), int(row[4], 16)
    require(size > 0, 'empty symbol: ' + name)
    return start, start + size


def instructions(disassembly, name, bounds):
    start, end = bounds
    label = f'{start:08x} <{name}>:'
    lines = disassembly.splitlines()
    require(lines.count(label) == 1, 'missing/ambiguous label: ' + name)
    cursor = start
    out = []
    for line in lines[lines.index(label)+1:]:
        if not line.strip():
            continue
        m = re.fullmatch(r'\s*([0-9a-f]+):\s*([0-9a-f]{2,6})\s+(\S+)(?:\s+(.*))?', line.rstrip())
        if cursor == end:
            break
        require(m is not None, 'unparsed/truncated instruction: ' + name)
        address, raw, op, args = m.groups()
        address = int(address, 16)
        require(address == cursor and len(raw) in (2, 4, 6), 'instruction gap/overlap: ' + name)
        require(op != '.byte' or raw == '00', 'unexpected data in function: ' + name)
        cursor += len(raw)//2
        require(cursor <= end, 'instruction exceeds symbol: ' + name)
        out.append((address, op, args or '', line))
    require(cursor == end and out, 'incomplete symbol span: ' + name)
    return out


def literal(disassembly, address):
    matches = re.findall(rf'^\s*{address:08x}:\s*((?:[0-9a-f]{{2}}\s+){{3}}[0-9a-f]{{2}})\s*$', disassembly, re.M)
    require(len(matches) == 1, f'missing/ambiguous literal at {address:08x}')
    return int.from_bytes(bytes.fromhex(matches[0]), 'little')


def audit(table, disassembly, direct=False):
    require(re.findall(r'^Disassembly of section (.*):$', disassembly, re.M) == ['.iram0.text'],
            'expected complete IRAM section only')
    name = 'p15_sample_tick'
    span = symbol(table, name, 'F', '.iram0.text')
    sink = symbol(table, '_ZN12_GLOBAL__N_14sinkE', 'O', '.dram0.data')
    require(sink[1]-sink[0] == 540, 'unexpected ClockSink layout')
    code = instructions(disassembly, name, span)
    starts = {a for a, op, _, _ in code if op != '.byte'}
    literals = set()
    for _, op, args, _ in code:
        require(not op.startswith(('call', 'jx', 'ill', 'loop')), 'unexpected callback opcode: ' + op)
        if op.startswith('b') or op == 'j':
            m = re.search(r'\b([0-9a-f]{8})\s+<', args)
            require(m is not None and int(m[1], 16) in starts, 'callback branch escapes code or enters data')
        if op == 'l32r':
            m = re.search(r'\b([0-9a-f]{8})\s+<', args)
            require(m is not None, 'unresolved callback literal')
            literals.add(literal(disassembly, int(m[1], 16)))
    require(literals == {0x3ff48488, 0xf807ffff}, 'unexpected GPIO26 register/mask literals')
    wrapper_name = 'p17_timer_irq' if direct else 'timer_isr_default'
    wrapper = instructions(disassembly, wrapper_name, symbol(table, wrapper_name, 'F', '.iram0.text'))
    wrapper_starts = {a for a, op, _, _ in wrapper if op != '.byte'}
    calls = []
    for _, op, args, _ in wrapper:
        if direct:
            require(not op.startswith(('callx', 'jx', 'ill', 'loop')), 'unexpected direct handler opcode: ' + op)
            if op.startswith('b') or op == 'j':
                m = re.search(r'\b([0-9a-f]{8})\s+<', args)
                require(m is not None and int(m[1], 16) in wrapper_starts, 'direct handler branch escapes code or enters data')
        if op.startswith('callx'):
            calls.append('indirect ' + args)
        elif op.startswith('call'):
            m = re.fullmatch(r'([0-9a-f]+) <([^>]+)>', args)
            require(m is not None, 'unresolved wrapper direct call')
            target = symbol(table, m[2], 'F', '.iram0.text')
            require(target[0] == int(m[1], 16), 'wrapper call address mismatch')
            calls.append(m[2])
    require(calls, 'wrapper calls missing')
    if direct:
        require(set(calls) == {'timer_spinlock_take', 'timer_group_get_intr_status_in_isr',
                               'timer_group_clr_intr_status_in_isr', 'p15_sample_tick',
                               'timer_group_enable_alarm_in_isr', 'timer_spinlock_give'},
                'unexpected direct handler call targets')
    summary = (f'Direct callback PASS: {span[1]-span[0]} bytes, {len(code)} decoded rows, '
               f'zero call/jx; sink {sink[0]:08x}, 540 bytes; DAC literals verified.\n'
               f'Wrapper first-level targets: {", ".join(calls)}\n'
               'Transitive interrupt closure, lock contention and physical timing: NOT QUALIFIED.\n')
    return summary, f'{span[0]:08x} <{name}>:\n' + '\n'.join(row[3] for row in code)+'\n', '\n'.join(row[3] for row in wrapper)+'\n'


def negative_controls(table, disassembly, direct=False):
    span = symbol(table, 'p15_sample_tick', 'F', '.iram0.text')
    code = instructions(disassembly, 'p15_sample_tick', span)
    label = f'{span[0]:08x} <p15_sample_tick>:'
    branch = next(row for row in code if row[1] == 'j')
    controls = [
        (table, disassembly.replace(label, label.replace('>:', '+0x0>:'), 1)),
        (table, disassembly.replace(code[-1][3], '', 1)),
        (table, disassembly.replace(code[0][3], code[0][3].replace('entry', 'callx8'), 1)),
        (table, disassembly.replace(branch[3], re.sub(r'\b[0-9a-f]{8}\s+<', '400d0000 <', branch[3]), 1)),
        (table, disassembly.replace('88 84 f4 3f', '89 84 f4 3f', 1)),
        (re.sub(r'(?m)^([^\n]*?)\.iram0\.text([^\n]* p15_sample_tick)$', r'\1.flash.text\2', table), disassembly),
        (table+'\n'+next(line for line in table.splitlines() if line.endswith(' p15_sample_tick')), disassembly),
    ]
    for i, (bad_table, bad_disassembly) in enumerate(controls, 1):
        try:
            audit(bad_table, bad_disassembly, direct)
        except AuditError:
            continue
        raise AuditError(f'negative control {i} accepted')
    return len(controls)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('receipts', type=Path)
    parser.add_argument('--direct-handler', action='store_true')
    args = parser.parse_args()
    table = (args.receipts/'symbols.txt').read_text()
    disassembly = (args.receipts/'iram-disassembly.txt').read_text()
    summary, callback, wrapper = audit(table, disassembly, args.direct_handler)
    count = negative_controls(table, disassembly, args.direct_handler)
    summary += f'Negative controls rejected: {count}/{count}\n'
    (args.receipts/'callback.txt').write_text(callback)
    (args.receipts/'timer-wrapper.txt').write_text(wrapper)
    (args.receipts/'callback-audit.txt').write_text(summary)
    print(summary, end='')
