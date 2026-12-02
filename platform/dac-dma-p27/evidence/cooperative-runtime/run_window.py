#!/usr/bin/env python3
"""Reproduce the exact staged-TU window, or prepare a fresh inert link stage."""
import hashlib
import json
import pathlib
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
MAIN = 'project/main/'
PINS = {
    'main.cpp': 'e8a510353c901913ec122c49aa15723b2fee09ab',
    'dma_session.hpp': 'fa1390dfa5193eba576d7c285acc27d25d129b6a',
    'idf_bridge.hpp': '2f805df8281f6a43ae8886017a7c2019b4c3baf3',
    'shutdown_supervisor.hpp': 'b986dc3195d52e3b952187a0685b9eaf08a3ce53',
    'lease_monitor.hpp': '73156fc80f7a0c27c4781e8efa8ed15f514ff796',
    'fresh_intent.hpp': 'd695f23c6f1e39e37ecc048fe8cf3856c7432157',
    'consumer/core.hpp': '795adf3691a93badda0371e4c4f7b07d64b5ef7f',
    'consumer/panel.hpp': '0c36fdd78f9c857e3c0d02e782d099dc42f6bc78',
    'consumer/strip.hpp': '504f71f4948ad62c320e171ee5952f560224bb0a',
    'consumer/touch.hpp': 'b4cecd86d4691b0a9fe8c785e011b5033e0cf001',
}
MOCK = {'driver/dac_continuous.h': '13b772fbf5113b9f03c0e9f6caf03998df4973a7',
        'esp_attr.h': '1baae9f69ca2389e29b1cc8f61a5a89d06eb9515',
        'sdkconfig.h': '24bbab314fc63e9807c3cf3372ae5fa37a722750'}
TARGET = {
    'project/CMakeLists.txt': '9b1519c5e7988378027c46130329673819777d9d',
    'project/sdkconfig.defaults': 'be25168231f4a792145cce3a71949ddfa9069b41',
    MAIN+'CMakeLists.txt': 'f2a569ea723240f924b64a7b0d9f3d1d912dad13',
    'overlay/components/esp_driver_dac/dac_continuous.c': 'c729391d052f8892e3e959cd92d93161ceaba71e',
    'overlay/components/esp_driver_dac/dac_common.c': '567de7430375a5324039632e60bba152b479e3ae',
    'overlay/components/esp_driver_dac/linker.lf': '6031cc7419d2b4a872fd1893f4f2c0bdae8c3b78',
}


def blob(raw):
    return hashlib.sha1(b'blob '+str(len(raw)).encode()+b'\0'+raw).hexdigest()


def require(path, pin):
    raw = path.read_bytes()
    if blob(raw) != pin:
        raise ValueError('wrong blob: '+str(path))
    return raw


def compose(stage, out, target=False):
    if out.exists() or out.is_symlink() or out.is_relative_to(stage) or out.is_relative_to(HERE):
        raise ValueError('output must be fresh and separate')
    pins = {MAIN+name: pin for name, pin in PINS.items()}
    if target:
        pins.update(TARGET)
    files = {name: require(stage/name, pin) for name, pin in pins.items()}
    files[MAIN+'cooperative.hpp'] = require(HERE/'cooperative.hpp','5ceca9381a7bd0c927a4abaae2ef9b1f3b592d15')
    files[MAIN+'running_window.hpp'] = require(HERE/'running_window.hpp','90420345535458684025c959ac9817e331bdd537')
    files[MAIN+'staged_window.inc'] = (HERE/'staged_window.inc').read_bytes()
    files[MAIN+'main.cpp'] += b'\n#include "staged_window.inc"\n'
    if target:
        files[MAIN+'CMakeLists.txt'] += b'\ntarget_link_options(${COMPONENT_LIB} INTERFACE "-Wl,-u,cyd_dma_cooperative_step")\n'
    out.mkdir()
    for name, raw in files.items():
        path = out/name
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_bytes(raw)
    (out/'window-manifest.json').write_text(json.dumps({'base_blobs':pins,'output_blobs':{name:blob(raw) for name,raw in files.items()}},sort_keys=True,indent=2)+'\n')
    print('composed pinned stage; no SDK changes or target execution',flush=True)


def host(stage, mocks, compiler):
    for name,pin in MOCK.items():
        require(mocks/name,pin)
    with tempfile.TemporaryDirectory(prefix='p27-window-') as tmp:
        temp=pathlib.Path(tmp)
        compose(stage,temp/'stage')
        main=temp/'stage'/MAIN
        flags=[compiler,'-std=c++17','-O1','-g','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-fno-sanitize-recover=all','-no-pie']
        exe=temp/'test'
        subprocess.run(flags+[str(HERE/'window_test.cpp'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True,timeout=30)
        subprocess.run(flags+[str(HERE/'deadline_test.cpp'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True,timeout=30)
        subprocess.run(flags+[str(HERE/'refill_touch_test.cpp'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True,timeout=30)
        subprocess.run(flags+[str(HERE/'deadline_metrics_test.cpp'),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True,timeout=30)
        subprocess.run(flags+['-DESP_PLATFORM','-I',str(main),'-I',str(main/'consumer'),'-I',str(mocks),str(HERE/'staged_window_test.cpp'),'-o',str(exe)],check=True)
        for mode in ('music','flush','pressure','late','lease','denied','transfer','panic','panic-denied'):
            subprocess.run([str(exe),mode],check=True,timeout=30)
        print(compiler,'actual staged TU host PASS',flush=True)


if __name__=='__main__':
    if len(sys.argv)==5 and sys.argv[1]=='host':
        host(pathlib.Path(sys.argv[2]).resolve(),pathlib.Path(sys.argv[3]).resolve(),sys.argv[4])
    elif len(sys.argv)==4 and sys.argv[1]=='target-stage':
        compose(pathlib.Path(sys.argv[2]).resolve(),pathlib.Path(sys.argv[3]).resolve(),True)
    else:
        raise SystemExit('usage: run_window.py host PREPARED_STAGE MOCK_ROOT COMPILER | target-stage PREPARED_STAGE FRESH_OUTPUT')
