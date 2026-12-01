#!/usr/bin/env python3
"""Assemble an inert cumulative P27 project and SDK overlay; never edit the SDK."""
import hashlib
import json
import pathlib
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
SDK_HEAD = 'f5c3654a1c2d2a01f7f67def7a0dc48e691f63c0'
CONSUMER_HEAD = '68e0d8606dd20099e1e4d3fef950182ae60f1b9d'
PINS = {
    'patch_start.py':'e337a6c63f5789abcef26088294f9f0eab7aa8cc',
    'patch_alloc.py':'acf2589f22345f6d7b25c3568a07a78fecc6b3a1',
    'patch_neutral.py':'b282b35cf5a0ac1aca113d85fc945ff4634e7e4b',
    'evidence/callback-close/close_witness.py':'c6eaa809c277e9546d11865637d316acc5bba47a',
    'evidence/disable-errors/disable_errors.py':'4a2b3feb404e0e269ea48dd7501d876b066bb57a',
    'evidence/disable-errors/rtc-deinit/rtc_witness.py':'6ec724c8acdd6ea8842234a567a108349bb04525',
    'dma_session.hpp':'ac9334f9b10a51551d36b08d6a87befccf12a6c3',
    'idf_bridge.hpp':'b27d7847c7375c0bac497f9343dd79da6e15ce96',
    'lease_monitor.hpp':'73156fc80f7a0c27c4781e8efa8ed15f514ff796',
    'fresh_intent.hpp':'d695f23c6f1e39e37ecc048fe8cf3856c7432157',
    'target/CMakeLists.txt':'9b1519c5e7988378027c46130329673819777d9d',
    'target/sdkconfig.defaults':'be25168231f4a792145cce3a71949ddfa9069b41',
    'audit_iram.py':'c876f15985e9a8d927beceb4898d2792388af739',
}
DAC = 'components/esp_driver_dac/'
SDK_PINS = {
    DAC+'dac_continuous.c':'b3f8f9c25e01c374879dd5b3479e8d64b5327dc8',
    DAC+'dac_common.c':'26cd466b5b1be97980d39e5d185e3e36b234e3c3',
    DAC+'linker.lf':'c58fa57831d5bb69bf4eb800aea6226eeb692c8f',
    DAC+'include/driver/dac_continuous.h':'ad7668309f89f55ff32d2dacbf67889131f6957d',
    'components/newlib/platform_include/assert.h':'1834290fc64d843b408f4bf247ade13a99fc0e63',
    'components/newlib/assert.c':'633b19af918e8eacd6fe02a4f1cf0434b64a7e55',
}
CONSUMER_PINS = {
    'core.hpp':'795adf3691a93badda0371e4c4f7b07d64b5ef7f',
    'panel.hpp':'0c36fdd78f9c857e3c0d02e782d099dc42f6bc78',
    'strip.hpp':'504f71f4948ad62c320e171ee5952f560224bb0a',
    'touch.hpp':'b4cecd86d4691b0a9fe8c785e011b5033e0cf001',
}
def blob(raw):
    return hashlib.sha1(b'blob '+str(len(raw)).encode()+b'\0'+raw).hexdigest()

def require(raw, pin, name):
    if blob(raw) != pin:
        raise ValueError('wrong blob: '+name)
    return raw

def checked(root, pins):
    return {name:require((root/name).read_bytes(), pin, name) for name,pin in pins.items()}

def head(path, expected):
    actual = subprocess.check_output(['git','-C',str(path),'rev-parse','HEAD'],text=True).strip()
    if actual != expected:
        raise ValueError('wrong checkout: '+str(path))

def assemble(sdk, consumer, supervisor, out):
    # All inputs are validated before creating any output or importing transforms.
    if out.exists() or out.is_symlink() or any(out.is_relative_to(x) for x in (ROOT, sdk, consumer, supervisor)):
        raise ValueError('output must be a fresh separate directory')
    head(sdk, SDK_HEAD)
    head(consumer, CONSUMER_HEAD)
    source = checked(ROOT,PINS)
    upstream = checked(sdk,SDK_PINS)
    grimoire = checked(consumer/'instruments/fm1-ports/grimoire',CONSUMER_PINS)
    sup = require(supervisor.read_bytes(),'b986dc3195d52e3b952187a0685b9eaf08a3ce53','QA054 supervisor')
    sys.dont_write_bytecode = True
    sys.path[:0] = [str(ROOT),str(ROOT/'evidence/callback-close'),str(ROOT/'evidence/disable-errors'),str(ROOT/'evidence/disable-errors/rtc-deinit')]
    import patch_start, patch_alloc, patch_neutral, close_witness, disable_errors, rtc_witness
    r9,_,_ = patch_start.transform(upstream[DAC+'dac_continuous.c'].decode())
    r11,_,_ = patch_alloc.transform(r9)
    r12,_,_ = patch_neutral.checked_overlay(upstream[DAC+'dac_continuous.c'],r11.encode())
    driver = require(disable_errors.transform(r12.encode()),'c729391d052f8892e3e959cd92d93161ceaba71e','cumulative DAC driver')
    common = require(rtc_witness.transform(upstream[DAC+'dac_common.c']),'567de7430375a5324039632e60bba152b479e3ae','cumulative DAC common')
    lf = upstream[DAC+'linker.lf']
    line = b'        dac_continuous: dac_continuous_write_asynchronously (noflash)\n'
    if lf.count(line) != 1:
        raise ValueError('wrong linker shape')
    lf = require(lf.replace(line,line+b'        dac_continuous: s_dac_load_data_into_buf (noflash)\n',1),'6031cc7419d2b4a872fd1893f4f2c0bdae8c3b78','linker overlay')
    session, bridge = close_witness.transform(source['dma_session.hpp'].decode(),source['idf_bridge.hpp'].decode())
    files = {
        'overlay/'+DAC+'dac_continuous.c':driver,
        'overlay/'+DAC+'dac_common.c':common,
        'overlay/'+DAC+'linker.lf':lf,
        'project/CMakeLists.txt':source['target/CMakeLists.txt'],
        'project/sdkconfig.defaults':source['target/sdkconfig.defaults'],
        'project/main/CMakeLists.txt':(HERE/'CMakeLists.txt').read_bytes(),
        'project/main/main.cpp':(HERE/'main.cpp').read_bytes(),
        'project/main/dma_session.hpp':require(session.encode(),'fa1390dfa5193eba576d7c285acc27d25d129b6a','callback-close Session'),
        'project/main/idf_bridge.hpp':require(bridge.encode(),'2f805df8281f6a43ae8886017a7c2019b4c3baf3','callback-close bridge'),
        'project/main/shutdown_supervisor.hpp':sup,
        'project/main/lease_monitor.hpp':source['lease_monitor.hpp'],
        'project/main/fresh_intent.hpp':source['fresh_intent.hpp'],
    }
    files.update({'project/main/consumer/'+name:raw for name,raw in grimoire.items()})
    out.mkdir(parents=False,exist_ok=False)
    for name,raw in files.items():
        path=out/name
        path.parent.mkdir(parents=True,exist_ok=True)
        with path.open('xb') as stream:
            stream.write(raw)
    manifest={'sdk_head':SDK_HEAD,'consumer_head':CONSUMER_HEAD,'platform_inputs':PINS,'sdk_inputs':SDK_PINS,
              'consumer_inputs':CONSUMER_PINS,'output_blobs':{name:blob(raw) for name,raw in files.items()}}
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2,sort_keys=True)+'\n')
    print('prepared inert project; SDK unmodified; target NOT RUN')

if __name__ == '__main__':
    if len(sys.argv)!=5:
        raise SystemExit('usage: prepare.py SDK_CHECKOUT CONSUMER_CHECKOUT QA054_HEADER FRESH_OUTPUT')
    assemble(*(pathlib.Path(x).resolve() for x in sys.argv[1:]))
