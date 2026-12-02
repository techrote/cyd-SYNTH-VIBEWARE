#!/usr/bin/env python3
"""Cumulative host witness: exact candidate headers and SDK bodies, no target."""
import hashlib
import pathlib
import subprocess
import sys
import tempfile

HEADERS = {
    'dma_session.hpp':'fa1390dfa5193eba576d7c285acc27d25d129b6a',
    'idf_bridge.hpp':'2f805df8281f6a43ae8886017a7c2019b4c3baf3',
    'shutdown_supervisor.hpp':'b986dc3195d52e3b952187a0685b9eaf08a3ce53',
}
BODIES = {
    'original_outer.inc':'c0c77c528d5ff6ed7360d5b975a39652c995d64e',
    'original_low.inc':'3b55d627debead39a2216a1f911a1965b50dbade',
    'patched_outer.inc':'4b55e14fa8b5f11549c92a3edaa166bea6a8f92d',
    'patched_low.inc':'611781726c5623e6c392c88b49d43960edac7275',
}
MOCK = '13b772fbf5113b9f03c0e9f6caf03998df4973a7'
HERE = pathlib.Path(__file__).resolve().parent


def require(raw,pin,name):
    if hashlib.sha1(b'blob '+str(len(raw)).encode()+b'\0'+raw).hexdigest()!=pin:
        raise ValueError('wrong blob: '+name)
    return raw


def extract(root,driver_pin,common_pin,prefix):
    driver = require((root/'dac_continuous.c').read_bytes(),driver_pin,'driver')
    common = require((root/'dac_common.c').read_bytes(),common_pin,'common')
    start=b'esp_err_t dac_continuous_disable('
    end=b'\nesp_err_t dac_continuous_start_async_writing('
    low=b'esp_err_t dac_priv_disable_channel('
    if driver.count(start)!=1 or driver.count(end)!=1 or common.count(low)!=1:
        raise ValueError('wrong SDK boundaries')
    a=driver.index(start)
    return {prefix+'_outer.inc':driver[a:driver.index(end,a)],prefix+'_low.inc':common[common.index(low):]}


def inputs(args):
    if len(args)==2 and args[0]=='--excerpts':
        p=pathlib.Path(args[1])
        headers={n:(p/n).read_bytes() for n in HEADERS}
        bodies={n:(p/n).read_bytes() for n in BODIES}
        mock=(p/'driver/dac_continuous.h').read_bytes()
    elif len(args)==2:
        stage,sdk=map(pathlib.Path,args)
        headers={n:(stage/'project/main'/n).read_bytes() for n in HEADERS}
        dac='components/esp_driver_dac'
        bodies=extract(sdk/dac,'b3f8f9c25e01c374879dd5b3479e8d64b5327dc8','26cd466b5b1be97980d39e5d185e3e36b234e3c3','original')
        bodies.update(extract(stage/'overlay'/dac,'c729391d052f8892e3e959cd92d93161ceaba71e','567de7430375a5324039632e60bba152b479e3ae','patched'))
        mock=(HERE.parent.parent/'mock/driver/dac_continuous.h').read_bytes()
    else:
        raise ValueError('usage: run_host.py STAGE UNMODIFIED_SDK | --excerpts PINNED_EXCERPTS')
    for name,pin in {**HEADERS,**BODIES}.items():
        require((headers|bodies)[name],pin,name)
    return headers,bodies,require(mock,MOCK,'mock driver')


def main():
    headers,bodies,mock=inputs(sys.argv[1:])
    with tempfile.TemporaryDirectory() as d:
        p=pathlib.Path(d)
        for name,raw in headers.items():
            (p/name).write_bytes(raw)
        (p/'driver').mkdir()
        (p/'driver/dac_continuous.h').write_bytes(mock)
        (p/'esp_attr.h').write_text('#pragma once\n#define IRAM_ATTR\n')
        (p/'sdkconfig.h').write_text('#pragma once\n#define CONFIG_DAC_DMA_AUTO_16BIT_ALIGN 1\n')
        (p/'test.cpp').write_bytes((HERE/'test.cpp').read_bytes())
        for cc in ('g++','clang++'):
            for pm in (False,True):
                for negative in ('','outer','low'):
                    for name in ('outer','low'):
                        prefix='original' if negative==name else 'patched'
                        (p/(name+'.inc')).write_bytes(bodies[prefix+'_'+name+'.inc'])
                    cmd=[cc,'-std=c++17','-O1','-g','-Wall','-Wextra','-Werror','-pthread',
                         '-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie','-I',str(p)]
                    if pm:cmd+=['-DCONFIG_PM_ENABLE=1']
                    subprocess.run(cmd+[str(p/'test.cpp'),'-o',str(p/'test')],check=True)
                    res=subprocess.run([str(p/'test')],capture_output=True,text=True,timeout=10)
                    if res.returncode!=(42 if negative else 0) or (negative and f'mask={1 if negative=="outer" else 2}' not in res.stderr):
                        raise RuntimeError((res.returncode,res.stdout,res.stderr))
                    print(cc,'PM',pm,negative or 'corrected',(res.stdout+res.stderr).strip(),flush=True)


if __name__=='__main__':
    main()
