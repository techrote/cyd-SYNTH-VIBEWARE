#!/usr/bin/env python3
"""Host-only exact-input callback-close experiment; no SDK or firmware mutation."""
import hashlib
import pathlib
import shutil
import subprocess
import sys
import tempfile

PINS = {
    'dma_session.hpp': 'ac9334f9b10a51551d36b08d6a87befccf12a6c3',
    'idf_bridge.hpp': 'b27d7847c7375c0bac497f9343dd79da6e15ce96',
    'mock/driver/dac_continuous.h': '13b772fbf5113b9f03c0e9f6caf03998df4973a7',
}


def blob(data):
    return hashlib.sha1(f'blob {len(data)}\0'.encode() + data).hexdigest()


def replace_once(s, before, after):
    if s.count(before) != 1:
        raise ValueError('unexpected source shape: ' + before)
    return s.replace(before, after, 1)


def transform(session, bridge):
    session = replace_once(session, '    unsigned drain_token_', '''    // Callback admission is distinct from session fault/musical mute.
    // Close never waits; ACTIVE remains set until the admitted callback exits.
    enum : unsigned { callback_active=1, callback_closed=2 };
    std::atomic<unsigned> callback_gate_{0};
    unsigned drain_token_''')
    session = replace_once(session, '    bool push(const std::int16_t* pcm){', '''    CYD_DMA_ISR_INLINE bool begin_callback(){
        unsigned expected=0;
        if(callback_gate_.compare_exchange_strong(expected,callback_active,std::memory_order_acq_rel))return true;
        if(expected==callback_active)panic(); // unexpected overlapping callback
        return false;
    }
    CYD_DMA_ISR_INLINE void end_callback(){
        callback_gate_.fetch_and(~callback_active,std::memory_order_acq_rel);
    }
    // Worker only, after independent isolation. False means an admitted
    // callback may still use DMA; retain all resources and refuse cleanup.
    bool close_callbacks(){
        return !(callback_gate_.fetch_or(callback_closed,std::memory_order_acq_rel)&callback_active);
    }
    bool push(const std::int16_t* pcm){''')
    bridge = replace_once(bridge, '        if(!e){s.panic();return false;}', '''        if(!s.begin_callback())return false;
        if(!e){s.panic();s.end_callback();return false;}''')
    bridge = replace_once(bridge, '        });return false;', '        });s.end_callback();return false;')
    bridge = replace_once(bridge, '''        if(!admit(isolated)||!enabled_)return false;
        enabled_=false;
        return dac_continuous_disable(handle_)==ESP_OK;''', '''        if(!admit(isolated))return false;
        const bool idle=session_.close_callbacks();
        if(!enabled_)return false;
        enabled_=false; // one attempt even when callback ownership is uncertain
        if(!idle)return false;
        return dac_continuous_disable(handle_)==ESP_OK;''')
    return session, bridge


def run(root):
    data = {name: (root / name).read_bytes() for name in PINS}
    for name, expected in PINS.items():
        if blob(data[name]) != expected:
            raise ValueError('wrong Git blob: ' + name)
    original = tuple(data[n].decode() for n in ('dma_session.hpp', 'idf_bridge.hpp'))
    patched = transform(*original)
    for name, code in zip(('dma_session.hpp', 'idf_bridge.hpp'), patched):
        print('candidate', name, blob(code.encode()), flush=True)
    with tempfile.TemporaryDirectory(prefix='p27-close-') as tmp:
        temp = pathlib.Path(tmp)
        (temp / 'driver').mkdir()
        (temp / 'driver/dac_continuous.h').write_bytes(data['mock/driver/dac_continuous.h'])
        (temp / 'esp_attr.h').write_text('#pragma once\n#define IRAM_ATTR\n')
        (temp / 'sdkconfig.h').write_text('#pragma once\n#define CONFIG_DAC_DMA_AUTO_16BIT_ALIGN 1\n')
        shutil.copyfile(pathlib.Path(__file__).with_name('close_test.cpp'), temp / 'close_test.cpp')
        for compiler in ('g++', 'clang++'):
            for corrected, sources in ((True, patched), (False, original)):
                for name, code in zip(('dma_session.hpp', 'idf_bridge.hpp'), sources):
                    (temp / name).write_text(code)
                exe = temp / 'witness'
                subprocess.run([compiler, '-std=c++17', '-O1', '-g', '-pthread', '-Wall', '-Wextra',
                                '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie',
                                '-I', str(temp), str(temp / 'close_test.cpp'), '-o', str(exe)], check=True)
                for mode in (('all',) if corrected else ('late', 'busy', 'closing')):
                    ret = subprocess.run([str(exe), mode], timeout=30).returncode
                    if ret != (0 if corrected else 42):
                        raise RuntimeError(f'{compiler} corrected={corrected} mode={mode} rc={ret}')
                print(compiler, 'corrected PASS' if corrected else '3 predecessor controls reproduced', flush=True)


if __name__ == '__main__':
    run(pathlib.Path(sys.argv[1]))
