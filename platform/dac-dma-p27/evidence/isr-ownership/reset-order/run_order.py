#!/usr/bin/env python3
"""Host-only shutdown-order comparison. No SDK modifications or target activation."""
import hashlib
import pathlib
import subprocess
import sys
import tempfile

PINS = ('c0c77c528d5ff6ed7360d5b975a39652c995d64e',
        'a19355377319a12e8d54f9cda2b56f9a77004ce1',
        '66e431674b38e8c6ad4845abd55f647d39c1dd58')


def blob(data):
    return hashlib.sha1(f'blob {len(data)}\0'.encode() + data).hexdigest()


def extract(data, start):
    if data.count(start) != 1:
        raise ValueError('ambiguous function start')
    i = data.index(start)
    return data[i:data.index(b'\n}\n', i)+3]


def inputs(args):
    if len(args) == 2:
        driver, peripheral = [pathlib.Path(x).read_bytes() for x in args]
        if (blob(driver), blob(peripheral)) != ('b3f8f9c25e01c374879dd5b3479e8d64b5327dc8', '8402fa27091caaae9e78e943f0ee0422a208c9f3'):
            raise ValueError('wrong full source identity')
        bodies = (extract(driver, b'esp_err_t dac_continuous_disable('),
                  extract(peripheral, b'static void s_dac_dma_periph_reset(') + b'\n' +
                  extract(peripheral, b'static void s_dac_dma_periph_stop('),
                  extract(peripheral, b'void dac_dma_periph_disable('))
    elif len(args) == 3:
        bodies = tuple(pathlib.Path(x).read_bytes() for x in args)
    else:
        raise ValueError('supply full driver + peripheral or three exact excerpts')
    if tuple(map(blob, bodies)) != PINS:
        raise ValueError('wrong excerpt identity')
    return bodies


def candidate(body):
    old = b'    dac_dma_periph_disable();\n    esp_intr_disable(handle->intr_handle);'
    if body.count(old) != 1:
        raise ValueError('unexpected shutdown order')
    # Comparison only: explicitly refuse peripheral operations if mask fails.
    # Existing error propagation must be composed before production use.
    return body.replace(old, b'    esp_err_t mask_result = esp_intr_disable(handle->intr_handle);\n'
                             b'    if (mask_result != ESP_OK) return mask_result;\n'
                             b'    dac_dma_periph_disable();', 1)


def main():
    disable, periph, wrapper = inputs(sys.argv[1:])
    fixture = pathlib.Path(__file__).with_name('order_test.cpp').resolve()
    with tempfile.TemporaryDirectory(prefix='p27-order-') as tmp:
        p = pathlib.Path(tmp)
        for name, data in [('original.inc', disable), ('candidate.inc', candidate(disable)),
                           ('periph.inc', periph), ('periph_disable.inc', wrapper)]:
            (p/name).write_bytes(data)
        for cc in ('g++', 'clang++'):
            for pm in (False, True):
                exe = p/'test'
                subprocess.run([cc, '-std=c++17', '-O1', '-g', '-pthread', '-Wall', '-Wextra', '-Werror',
                                '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie',
                                *(['-DCONFIG_PM_ENABLE=1'] if pm else []), '-I', tmp, str(fixture), '-o', str(exe)],
                               check=True, timeout=60)
                print(cc, 'PM', pm, flush=True)
                subprocess.run([str(exe)], check=True, timeout=20)


if __name__ == '__main__':
    main()
