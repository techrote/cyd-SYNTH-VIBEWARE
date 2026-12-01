#!/usr/bin/env python3
"""Host-only composition of exact P27 callback-close and QA054 supervisor."""
import pathlib
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent))
from close_witness import PINS, blob, transform


def main():
    platform, supervisor = map(pathlib.Path, sys.argv[1:])
    data = {name: (platform / name).read_bytes() for name in PINS}
    for name, expected in PINS.items():
        if blob(data[name]) != expected:
            raise ValueError('wrong P27 blob: ' + name)
    sup = (supervisor / 'shutdown_supervisor.hpp').read_bytes()
    if blob(sup) != 'b986dc3195d52e3b952187a0685b9eaf08a3ce53':
        raise ValueError('wrong QA054 supervisor')
    names = ('dma_session.hpp', 'idf_bridge.hpp')
    original = tuple(data[n].decode() for n in names)
    patched = transform(*original)
    if [blob(s.encode()) for s in patched] != ['fa1390dfa5193eba576d7c285acc27d25d129b6a', '2f805df8281f6a43ae8886017a7c2019b4c3baf3']:
        raise ValueError('wrong transformed source')
    for compiler in ('g++', 'clang++'):
        traces = []
        for corrected, sources in ((False, original), (True, patched)):
            with tempfile.TemporaryDirectory() as tmp:
                p = pathlib.Path(tmp)
                (p / 'driver').mkdir()
                (p / 'driver/dac_continuous.h').write_bytes(data['mock/driver/dac_continuous.h'])
                (p / 'esp_attr.h').write_text('#pragma once\n#define IRAM_ATTR\n')
                (p / 'sdkconfig.h').write_text('#pragma once\n#define CONFIG_DAC_DMA_AUTO_16BIT_ALIGN 1\n')
                (p / 'shutdown_supervisor.hpp').write_bytes(sup)
                for name, source in zip(names, sources):
                    (p / name).write_text(source)
                exe = p / 'test'
                subprocess.run([compiler, '-std=c++17', '-O1', '-g', '-pthread', '-Wall', '-Wextra', '-Werror',
                                '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie', '-I', str(p),
                                str(pathlib.Path(__file__).with_name('test.cpp').resolve()), '-o', str(exe)], check=True)
                traces.append(subprocess.check_output([str(exe), 'musical'], timeout=15))
                result = subprocess.run([str(exe), 'terminal'], timeout=15)
                if result.returncode != (0 if corrected else 42):
                    raise RuntimeError((compiler, corrected, result.returncode))
        if traces[0] != traces[1]:
            raise RuntimeError('musical trace mismatch')
        print(compiler, traces[0].decode().strip(), '; predecessor terminal defect reproduced', flush=True)


if __name__ == '__main__':
    main()
