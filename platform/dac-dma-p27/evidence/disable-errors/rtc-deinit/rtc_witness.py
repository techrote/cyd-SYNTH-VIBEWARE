#!/usr/bin/env python3
"""Pinned, host-only RTC deinit error propagation experiment; never installs SDK."""
import pathlib
import subprocess
import sys
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
from disable_errors import blob, START, END, transform_body

COMMON = '26cd466b5b1be97980d39e5d185e3e36b234e3c3'
OUTER = 'c0c77c528d5ff6ed7360d5b975a39652c995d64e'
OUTER_FULL = 'b3f8f9c25e01c374879dd5b3479e8d64b5327dc8'
TRANSFORM = '4a2b3feb404e0e269ea48dd7501d876b066bb57a'
LOW = 'esp_err_t dac_priv_disable_channel('


def transform(raw):
    if blob(raw) != COMMON:
        raise ValueError('wrong dac_common.c blob')
    source = raw.decode()
    if source.count(LOW) != 1:
        raise ValueError('wrong function boundary')
    pos = source.index(LOW)
    body = source[pos:]
    for old, new in [('    rtc_gpio_deinit(gpio_num);',
                      '    esp_err_t rtc_err = rtc_gpio_deinit(gpio_num);'),
                     ('    return ESP_OK;', '    return rtc_err;')]:
        if body.count(old) != 1:
            raise ValueError('wrong function body')
        body = body.replace(old, new, 1)
    return (source[:pos] + body).encode()


def main():
    common, outer = map(pathlib.Path, sys.argv[1:])
    raw = common.read_bytes()
    changed = transform(raw)
    outer_raw = outer.read_bytes()
    if blob(outer_raw) == OUTER_FULL:
        s = outer_raw.decode()
        outer_raw = s[s.index(START):s.index(END, s.index(START))].encode()
    if blob(outer_raw) != OUTER:
        raise ValueError('wrong outer body')
    if blob((pathlib.Path(__file__).resolve().parent.parent/'disable_errors.py').read_bytes()) != TRANSFORM:
        raise ValueError('wrong parent transform')
    for bad in (raw+b'\n', changed, b''):
        try:
            transform(bad)
        except ValueError:
            pass
        else:
            raise RuntimeError('bad input accepted')
    print('3 wrong-source refusals; patched common blob', blob(changed), flush=True)
    fixture = pathlib.Path(__file__).with_name('rtc_test.c').resolve()
    with tempfile.TemporaryDirectory() as d:
        p = pathlib.Path(d)
        (p/'outer.inc').write_text(transform_body(outer_raw.decode()))
        for cc in ('gcc','clang'):
            for pm in (False, True):
                for patched in (False, True):
                    source = (changed if patched else raw).decode()
                    (p/'low.inc').write_text(source[source.index(LOW):])
                    cmd = [cc,'-std=c11','-O1','-g','-Wall','-Wextra','-Werror',
                           '-fsanitize=address,undefined','-fno-sanitize-recover=all',
                           '-no-pie','-I',str(p)]
                    if pm:
                        cmd += ['-DCONFIG_PM_ENABLE=1']
                    subprocess.run(cmd+[str(fixture),'-o',str(p/'test')],check=True)
                    result = subprocess.run([str(p/'test')],capture_output=True,text=True,timeout=10)
                    if result.returncode != (0 if patched else 42):
                        raise RuntimeError((result.returncode,result.stdout,result.stderr))
                    print(cc,'PM',pm,'patched',patched,result.stdout.strip(),flush=True)


if __name__ == '__main__':
    main()
