#!/usr/bin/env python3
"""Inspect two linked ReadyOwner ELFs; emit receipt only, never firmware.
Supplementary check: does not replace the inherited #57 SDK/assertion/IRAM gates.
Default mode requires little-endian ELF32 Xtensa; --native-fixture is test only.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path

RETAINED = ('worker_start worker_stop shutdown_request shutdown_poll stage_block '
            'stage_touch stage_rows stage_mute stage_capture stage_intent stage_rearm '
            'stage_lease_poll cooperative_step cooperative_metrics cooperative_abi_sizes '
            'ready_step ready_mute ready_arm ready_metrics ready_profile').split()
RETAINED = tuple('cyd_dma_' + s for s in RETAINED)
PROFILE = RETAINED[-1]
ABI = 'cyd_dma_cooperative_abi_sizes'
OBJECT_SIZES = {PROFILE: 40, ABI: 36}
# Exact metrics_snapshot.inc 61284c0b694dedf9e092c5a41890ebca92811c35.
ABI_FIELDS = 'version metric stats running_window staged_window staged_alignment metrics_snapshot metrics_alignment pointer_bytes'.split()
FIELDS = 'version rows width height scratch owner owner_alignment raster metrics pointer_bytes'.split()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def inspect(path, rows, native_fixture=False):
    raw = Path(path).read_bytes()
    require(len(raw) >= 64 and raw[:4] == b'\x7fELF' and raw[5:7] == b'\x01\x01', 'not a little-endian ELF v1')
    cls = raw[4]
    require(cls in (1, 2), 'unsupported ELF class')
    hdr = struct.unpack_from('<HHI' + ('IIII' if cls == 1 else 'QQQI') + 'HHHHHH', raw, 16)
    etype, machine = hdr[:2]
    require(etype in (2, 3) if native_fixture else etype == 2, 'not a linked executable')
    require((cls == 1 and machine == 94) if not native_fixture else machine in (3, 62, 183),
            'wrong architecture for selected mode')
    # e_shoff, e_shentsize, e_shnum, e_shstrndx in ELF32 and ELF64.
    shoff = hdr[5]
    shentsize, shnum = hdr[-3:-1]
    sfmt = '<IIIIIIIIII' if cls == 1 else '<IIQQQQIIQQ'
    symfmt = '<IIIBBH' if cls == 1 else '<IBBHQQ'
    ssize = struct.calcsize(symfmt)
    require(shnum > 0 and shentsize == struct.calcsize(sfmt) and shoff + shentsize * shnum <= len(raw),
            'invalid/unsupported section table')
    sections = [struct.unpack_from(sfmt, raw, shoff + i * shentsize) for i in range(shnum)]

    # Require actual file-backed load mappings, not just allocated sections.
    phoff, phentsize, phnum = hdr[4], hdr[8], hdr[9]
    pfmt = '<IIIIIIII' if cls == 1 else '<IIQQQQQQ'
    require(0 < phnum < 65535 and phoff >= 16 + struct.calcsize('<HHI' + ('IIII' if cls == 1 else 'QQQI') + 'HHHHHH')
            and phentsize == struct.calcsize(pfmt) and phoff + phentsize * phnum <= len(raw),
            'invalid/unsupported program header table')
    loads = []
    limit = 1 << (32 if cls == 1 else 64)
    for i in range(phnum):
        entry = struct.unpack_from(pfmt, raw, phoff + i * phentsize)
        if cls == 1:
            kind, off, va, _pa, filesz, memsz, flags, align = entry
        else:
            kind, flags, off, va, _pa, filesz, memsz, align = entry
        if kind != 1:  # PT_LOAD
            continue
        require(filesz <= memsz and off + filesz <= len(raw) and va + memsz <= limit,
                'invalid PT_LOAD bounds')
        require(align in (0, 1) or (align & (align - 1) == 0 and off % align == va % align),
                'invalid PT_LOAD alignment')
        loads.append((off, va, filesz, memsz, flags))
    require(loads, 'no PT_LOAD segments')

    def mapped(name, sec, value, size):
        off = sec[4] + value - sec[3]
        require(sec[1] != 8 and off + size <= len(raw), 'symbol is not file-backed: ' + name)
        # Check all overlapping load ranges to refuse ambiguous mappings/permissions.
        overlapping = [seg for seg in loads if seg[3] and seg[1] < value + size and value < seg[1] + seg[3]]
        require(overlapping, 'no PT_LOAD mapping: ' + name)
        for poff, va, filesz, _memsz, flags in overlapping:
            require(va <= value and value + size <= va + filesz and poff + value - va == off,
                    'inconsistent or non-file-backed PT_LOAD mapping: ' + name)
            if name in OBJECT_SIZES:
                require(flags & 4 and not flags & 2, ('profile' if name == PROFILE else 'ABI') + ' PT_LOAD must be read-only: ' + name)
            else:
                require(flags & 1, 'function PT_LOAD must be executable: ' + name)

    def payload(sec):
        off, size = sec[4:6]
        require(sec[1] != 8 and off + size <= len(raw), 'section is not file-backed')
        return raw[off:off + size]

    found = {name: [] for name in (*RETAINED, 'app_main')}
    for sec in sections:
        if sec[1] != 2:  # SHT_SYMTAB, not duplicate DYNSYM entries
            continue
        require(sec[6] < shnum and sec[9] == ssize and sec[5] % ssize == 0, 'invalid symbol table')
        strings = payload(sections[sec[6]])
        for entry in struct.iter_unpack(symfmt, payload(sec)):
            if cls == 1:
                nameoff, value, size, info, other, index = entry
            else:
                nameoff, info, other, index, value, size = entry
            require(nameoff < len(strings), 'invalid symbol name offset')
            end = strings.find(b'\0', nameoff)
            require(end >= 0, 'unterminated symbol name')
            name = strings[nameoff:end].decode('utf-8', errors='replace')
            if name in found and index != 0:
                found[name].append((value, size, info, index))
    for name, entries in found.items():
        require(len(entries) == 1, 'missing or ambiguous defined symbol: ' + name)
        value, size, info, index = entries[0]
        require(0 < index < shnum and size > 0 and info >> 4 in (1, 2), 'invalid retained symbol: ' + name)
        sec = sections[index]
        require(sec[2] & 2 and sec[3] <= value and value + size <= sec[3] + sec[5], 'unmapped symbol: ' + name)
        if name in OBJECT_SIZES:
            require(info & 15 == 1 and size == OBJECT_SIZES[name] and not sec[2] & 1 and sec[1] == 1 and value % 4 == 0,
                    ('profile' if name == PROFILE else 'ABI') + ' must be a read-only object of exact size: ' + name)
        else:
            require(info & 15 == 2 and sec[2] & 4, 'not an executable function: ' + name)
        mapped(name, sec, value, size)
    value, size, info, index = found[PROFILE][0]
    sec = sections[index]
    require(size == 40 and info & 15 == 1 and not sec[2] & 1, 'profile must be a 40-byte read-only object')
    start = value - sec[3]
    words = struct.unpack_from('<10I', payload(sec), start)
    p = dict(zip(FIELDS, words))
    require(words[:5] == (1, rows, 320, 240, rows * 640), 'wrong profile version/rows/geometry/scratch')
    require(p['pointer_bytes'] == (4 if cls == 1 else 8), 'wrong ABI pointer width')
    align = p['owner_alignment']
    require(align > 0 and align & (align - 1) == 0 and p['owner'] >= p['scratch'] and p['owner'] % align == 0,
            'invalid owner size/alignment')
    require(p['raster'] > 0 and p['metrics'] > 0, 'empty raster/metrics size')
    value, size, info, index = found[ABI][0]
    sec = sections[index]
    abi = dict(zip(ABI_FIELDS, struct.unpack_from('<9I', payload(sec), value - sec[3])))
    require(abi['version'] == 1, 'wrong cooperative ABI version')
    require(abi['pointer_bytes'] == p['pointer_bytes'], 'wrong cooperative ABI pointer width')
    for k in ABI_FIELDS[1:-1]:
        require(0 < abi[k] <= 1048576, 'cooperative ABI value out of range: ' + k)
    for size_key, align_key in (('staged_window', 'staged_alignment'), ('metrics_snapshot', 'metrics_alignment')):
        alignment = abi[align_key]
        require(alignment & (alignment - 1) == 0 and abi[size_key] % alignment == 0,
                'invalid cooperative ABI alignment: ' + align_key)
    require(abi['stats'] >= abi['metric'] and abi['running_window'] >= abi['stats'] and
            abi['staged_window'] >= abi['running_window'] + p['scratch'] and
            p['owner'] >= abi['staged_window'] and abi['metrics_snapshot'] >= 2 * abi['stats'] and
            abi['metrics_snapshot'] == p['metrics'], 'inconsistent cooperative ABI sizes')
    return {'elf_sha256': hashlib.sha256(raw).hexdigest(), 'elf_class': 32 if cls == 1 else 64,
            'machine': machine, 'profile': p, 'cooperative_abi': abi, 'retained_symbols': sorted(RETAINED),
            'app_main_symbol_present': True, 'load_mapping_verified': True}


def compare(four, eight, native_fixture=False):
    a, b = inspect(four, 4, native_fixture), inspect(eight, 8, native_fixture)
    require(a['elf_sha256'] != b['elf_sha256'], 'identical ELF files')
    require((a['elf_class'], a['machine']) == (b['elf_class'], b['machine']), 'mixed architectures')
    x, y = a['profile'], b['profile']
    for k in ('version', 'width', 'height', 'raster', 'metrics', 'pointer_bytes', 'owner_alignment'):
        require(x[k] == y[k], 'profile mismatch: ' + k)
    ax, bx = a['cooperative_abi'], b['cooperative_abi']
    for k in ABI_FIELDS:
        if k != 'staged_window':
            require(ax[k] == bx[k], 'cooperative ABI mismatch: ' + k)
    require(ax['staged_window'] < bx['staged_window'], 'four-row staged window does not reduce size')
    require(x['owner'] < y['owner'], 'four-row owner does not reduce size')
    return {'scope': 'NATIVE_FIXTURE_ONLY' if native_fixture else 'XTENSA_LINK_RECEIPT_ONLY',
            'four': a, 'eight': b, 'owner_bytes_saved': y['owner'] - x['owner'],
            'scratch_bytes_saved': y['scratch'] - x['scratch'],
            'limitations': 'No target execution, timing, activation, inert-startup proof, IRAM or cache admission.'}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('four'); ap.add_argument('eight')
    ap.add_argument('--native-fixture', action='store_true', help='local native test only; never target admission')
    args = ap.parse_args()
    try:
        print(json.dumps(compare(args.four, args.eight, args.native_fixture), indent=2, sort_keys=True))
    except (OSError, ValueError, struct.error) as e:
        ap.exit(1, f'FAIL: {e}\n')


if __name__ == '__main__':
    main()
