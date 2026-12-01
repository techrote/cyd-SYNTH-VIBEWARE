#!/usr/bin/env python3
"""Pinned shared IRQ allocator witness; host only, no SDK mutation."""
import hashlib
import pathlib
import subprocess
import sys
import tempfile

UPSTREAM = 'f3513163be8451b7fbc27c931cd23ee7537600f7'
PINS = ('f4b46da80cc4e25af10ac25643136084a171794e', 'f2dc6fbbd0ba0942d276a1761e2764c5fea63988')
STARTS = (b'esp_err_t IRAM_ATTR esp_intr_disable(', b'static void IRAM_ATTR shared_intr_isr(')


def blob(data):
    return hashlib.sha1(f'blob {len(data)}\0'.encode() + data).hexdigest()


def inputs(args):
    if len(args) == 1:
        raw = pathlib.Path(args[0]).read_bytes()
        if blob(raw) != UPSTREAM:
            raise ValueError('wrong SDK blob')
        bodies = []
        for start in STARTS:
            if raw.count(start) != 1:
                raise ValueError('ambiguous body')
            i = raw.index(start)
            bodies.append(raw[i:raw.index(b'\n}\n', i) + 3])
    elif len(args) == 2:
        bodies = [pathlib.Path(p).read_bytes() for p in args]
    else:
        raise ValueError('supply intr_alloc.c or exact disable and dispatch bodies')
    if tuple(map(blob, bodies)) != PINS:
        raise ValueError('wrong extracted body identity')
    return bodies


def main():
    bodies = inputs(sys.argv[1:])
    fixture = pathlib.Path(__file__).with_name('mask_test.cpp').resolve()
    with tempfile.TemporaryDirectory(prefix='p27-mask-') as tmp:
        p = pathlib.Path(tmp)
        for name, body in zip(('disable.inc', 'dispatch.inc'), bodies):
            (p/name).write_bytes(body)
        for compiler in ('g++', 'clang++'):
            exe = p/'test'
            subprocess.run([compiler, '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                            '-pthread', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                            '-no-pie', '-I', tmp, str(fixture), '-o', str(exe)], check=True, timeout=60)
            print(compiler, flush=True)
            subprocess.run([str(exe)], check=True, timeout=10)


if __name__ == '__main__':
    main()
