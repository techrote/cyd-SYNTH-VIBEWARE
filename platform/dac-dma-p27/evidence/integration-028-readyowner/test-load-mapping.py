#!/usr/bin/env python3
"""Run actual native linked fixtures, then reject deliberately corrupted copies.
Mutants are never executed. This is not Xtensa or target evidence.
"""
import importlib.util
from pathlib import Path
import struct
import subprocess
import tempfile


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


here = Path(__file__).resolve().parent
old = load('old', here / 'original.py')
new = load('new', here / 'CYD-ReadyOwner-profile-receipt.py')


def build(root, compiler, rows):
    src = root / f'{compiler}-{rows}.cpp'
    exe = src.with_suffix('')
    src.write_text('extern "C" void app_main() {}\n' +
                   '\n'.join(f'extern "C" __attribute__((noinline)) void {n}() {{}}' for n in new.RETAINED[:-1]) +
                   f'\nextern "C" const unsigned {new.PROFILE}[] = {{1,{rows},320,240,{rows*640},{3480 if rows==4 else 6040},8,5244,648,8}};\n' +
                   'int main() { app_main(); return 0; }\n')
    subprocess.run([compiler, '-std=c++17', '-Wall', '-Wextra', '-Werror', '-O2', '-no-pie',
                    '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections', str(src), '-o', str(exe),
                    *['-Wl,-u,' + n for n in (*new.RETAINED, 'app_main')]], check=True)
    subprocess.run([str(exe)], check=True)
    return exe


def segments(raw):
    phoff = struct.unpack_from('<Q', raw, 32)[0]
    size, count = struct.unpack_from('<HH', raw, 54)
    assert size == 56
    return [(phoff+i*size, struct.unpack_from('<IIQQQQQQ', raw, phoff+i*size)) for i in range(count)]


def reject(a, b, label, expected):
    try:
        new.compare(a, b, True)
    except ValueError as e:
        assert expected in str(e), (label, str(e))
        print(f'PASS reject {label}: {e}')
    else:
        raise AssertionError('unexpected acceptance: ' + label)


with tempfile.TemporaryDirectory(prefix='ready owner load map ') as td:
    root = Path(td)
    for compiler in ('g++', 'clang++'):
        a, b = build(root, compiler, 4), build(root, compiler, 8)
        assert new.compare(a, b, True)['four']['load_mapping_verified']
        print('PASS actual executable pair', compiler)
        raw = a.read_bytes()
        # nm gives symbol VAs independently of the receipt parser.
        nm = subprocess.check_output(['nm', '-S', str(a)], text=True)
        sym = {line.split()[-1]: int(line.split()[0], 16) for line in nm.splitlines() if len(line.split()) == 4}
        def locate(name):
            va = sym[name]
            return next((p, v) for p, v in segments(raw) if v[0] == 1 and v[3] <= va < v[3]+v[5])
        pp, pv = locate(new.PROFILE)
        fp, fv = locate(new.RETAINED[0])
        assert pp != fp
        cases = [
            ('profile unmapped', pp, '<I', 0, 'no PT_LOAD mapping'),
            ('function unmapped', fp, '<I', 0, 'no PT_LOAD mapping'),
            ('profile writable', pp+4, '<I', pv[1]|2, 'profile PT_LOAD must be read-only'),
            ('function nonexecutable', fp+4, '<I', fv[1]&~1, 'function PT_LOAD must be executable'),
            ('file/VA mismatch', pp+8, '<Q', pv[2]+1, 'invalid PT_LOAD alignment'),
            ('file-backed extent removed', pp+32, '<Q', 0, 'inconsistent or non-file-backed'),
            ('file size exceeds memory', pp+32, '<Q', pv[6]+1, 'invalid PT_LOAD bounds'),
            ('program headers truncated', 32, '<Q', len(raw)-1, 'program header table'),
            ('wrong header stride', 54, '<H', 55, 'program header table'),
            ('extended count unsupported', 56, '<H', 65535, 'program header table'),
        ]
        for i,(label, pos, fmt, val, expected) in enumerate(cases):
            mutant = bytearray(raw)
            struct.pack_into(fmt, mutant, pos, val)
            bad = root / f'{compiler}-mutant-{i}'
            bad.write_bytes(mutant)
            if i < 4:
                assert old.compare(bad, b, True)['four']['app_main_symbol_present']
                print('REPRODUCED original false acceptance:', compiler, label)
            reject(bad, b, compiler+' '+label, expected)
        # Preserve alignment but shift the file mapping by one complete page.
        mutant = bytearray(raw)
        struct.pack_into('<Q', mutant, pp+8, pv[2]-pv[7] if pv[2]>=pv[7] else pv[2]+pv[7])
        bad = root / f'{compiler}-aligned-offset'
        bad.write_bytes(mutant)
        reject(bad, b, compiler+' aligned wrong file offset', 'inconsistent or non-file-backed')
