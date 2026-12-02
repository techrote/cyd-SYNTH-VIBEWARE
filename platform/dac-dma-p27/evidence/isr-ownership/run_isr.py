#!/usr/bin/env python3
"""Read-only pinned SDK ISR host witness; no firmware build or SDK modification."""
import hashlib
import pathlib
import subprocess
import sys
import tempfile

UPSTREAM = 'b3f8f9c25e01c374879dd5b3479e8d64b5327dc8'
BODY = '09acf059ccda96624bdf0132db627066509484c5'
REMOVE = 'ba7eb072ebe572c57507be3c4a5aff91a12409ed'


def blob(data):
    return hashlib.sha1(f'blob {len(data)}\0'.encode() + data).hexdigest()


def extract(s, start, end):
    if s.count(start) != 1:
        raise ValueError('ambiguous extraction start')
    i = s.index(start)
    return s[i:s.index(end, i) + len(end)]


def inputs(args):
    if len(args) == 1:
        raw = pathlib.Path(args[0]).read_bytes()
        if blob(raw) != UPSTREAM:
            raise ValueError('wrong upstream SDK blob')
        body = extract(raw, b'static void IRAM_ATTR s_dac_default_intr_handler', b'\n}\n')
        macro = extract(raw, b'#define DAC_STAILQ_REMOVE', b'} while (/*CONSTCOND*/0)\n')
    elif len(args) == 2:
        body, macro = (pathlib.Path(p).read_bytes() for p in args)
    else:
        raise ValueError('supply pinned dac_continuous.c or exact extracted body and macro')
    if blob(body) != BODY or blob(macro) != REMOVE:
        raise ValueError('wrong extracted source identity')
    return body, macro


def main():
    body, macro = inputs(sys.argv[1:])
    source = pathlib.Path(__file__).with_name('isr_test.c').resolve()
    with tempfile.TemporaryDirectory(prefix='p27-isr-') as tmp:
        p = pathlib.Path(tmp)
        (p/'body.inc').write_bytes(body)
        (p/'remove.inc').write_bytes(macro)
        for cc in ('gcc', 'clang'):
            exe = p/'test'
            subprocess.run([cc, '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                            '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie',
                            '-I', tmp, str(source), '-o', str(exe)], check=True, timeout=60)
            print(cc, flush=True)
            subprocess.run([str(exe)], check=True, timeout=10)


if __name__ == '__main__':
    main()
