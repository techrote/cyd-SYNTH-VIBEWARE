#!/usr/bin/env python3
"""Host-only composition; consumes pinned SDK and supervisor sources, no target activation."""
import pathlib
import subprocess
import sys
import tempfile
from disable_errors import blob, START, END, transform_body

PINS = {'idf_bridge.hpp':'b27d7847c7375c0bac497f9343dd79da6e15ce96',
        'dma_session.hpp':'ac9334f9b10a51551d36b08d6a87befccf12a6c3',
        'mock/driver/dac_continuous.h':'13b772fbf5113b9f03c0e9f6caf03998df4973a7'}
SUP = 'b986dc3195d52e3b952187a0685b9eaf08a3ce53'
BODY = 'c0c77c528d5ff6ed7360d5b975a39652c995d64e'
UPSTREAM = 'b3f8f9c25e01c374879dd5b3479e8d64b5327dc8'

def main():
    sdk, platform, supervisor = map(pathlib.Path, sys.argv[1:])
    raw=sdk.read_bytes()
    if blob(raw)==UPSTREAM:
        s=raw.decode();raw=s[s.index(START):s.index(END,s.index(START))].encode()
    if blob(raw)!=BODY: raise ValueError('exact SDK disable body required')
    for name,pin in PINS.items():
        if blob((platform/name).read_bytes())!=pin: raise ValueError('wrong platform input '+name)
    if blob((supervisor/'shutdown_supervisor.hpp').read_bytes())!=SUP: raise ValueError('wrong QA054 supervisor')
    fixture=pathlib.Path(__file__).with_name('compose_test.cpp').resolve()
    for compiler in ('g++','clang++'):
        for pm in (False,True):
            for patched in (False,True):
                with tempfile.TemporaryDirectory() as d:
                    p=pathlib.Path(d)
                    (p/'generated_disable.inc').write_text(transform_body(raw.decode()) if patched else raw.decode())
                    # Copy supervisor alone so its quoted include resolves the pinned platform header.
                    (p/'shutdown_supervisor.hpp').write_bytes((supervisor/'shutdown_supervisor.hpp').read_bytes())
                    cmd=[compiler,'-std=c++17','-O1','-g','-Wall','-Wextra','-Werror','-pthread','-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie','-I',str(p),'-I',str(platform.resolve()),'-I',str((platform/'mock').resolve())]
                    if pm:cmd+=['-DCONFIG_PM_ENABLE=1']
                    subprocess.run(cmd+[str(fixture),'-o',str(p/'test')],check=True)
                    res=subprocess.run([str(p/'test')],capture_output=True,text=True,timeout=10)
                    expected=0 if patched else 42
                    if res.returncode!=expected:raise RuntimeError((res.returncode,res.stdout,res.stderr))
                    print(compiler,'PM',pm,'patched',patched,(res.stdout+res.stderr).strip())

if __name__=='__main__': main()
