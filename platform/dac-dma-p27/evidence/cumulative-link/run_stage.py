#!/usr/bin/env python3
"""Run inherited musical and acquisition regressions against the actual staged TU."""
import hashlib
import pathlib
import subprocess
import sys
import tempfile

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
TESTS = {
    'target_link_test.cpp': ('ae25d06becaf7b520e4f63919528927132c17da5', 'callback_context', ('', 'denied', 'denied-mute', 'invalid', 'panic')),
    'acquisition_loss_test.cpp': ('512cf5fecc3fa8aed31e034527d01fad63031092', 'context', ('running', 'queued', 'denied')),
}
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


def require(path, pin):
    raw = path.read_bytes()
    if hashlib.sha1(b'blob ' + str(len(raw)).encode() + b'\0' + raw).hexdigest() != pin:
        raise ValueError('wrong blob: ' + str(path))
    return raw


def adapt(source, context):
    include = '#include "target/main/main.cpp"'
    entry = 'int main(int argc,char** argv){'
    stop = 'cyd_dma_worker_stop(permit)'
    if source.count(include) != 1 or source.count(entry) != 1 or source.count(stop) != 2:
        raise ValueError('unexpected inherited regression shape')
    helper = '''static unsigned model_clock(){return elapsed;}
static bool supervised_stop(cyd_dma::IsolationCheck gate){
    using State=cyd_dma::ShutdownSupervisor::State;
    assert(cyd_dma_shutdown_request(elapsed));
    assert(cyd_dma_shutdown_poll(elapsed)==unsigned(State::pending));
    if(!cyd_dma_worker_stop(gate,model_clock))return false;
    assert(cyd_dma_shutdown_poll(elapsed)==unsigned(State::disabled_retained));
    for(auto& d:dma)d.fill(0x55);
    const auto before=dma;
    for(auto& d:dma){
        dac_event_data_t e{d.data(),256,256};
        assert(!callbacks.on_convert_done(&mock_handle,&e,CONTEXT));
    }
    assert(dma==before && session.failed());
    assert(!cyd_dma_shutdown_request(elapsed));
    assert(!cyd_dma_worker_stop(gate,model_clock));
    assert(cyd_dma_shutdown_poll(elapsed)==unsigned(State::disabled_retained));
    return true;
}
'''.replace('CONTEXT', context)
    # Exercise the actual RGB565 staging hook while the musical pad is active.
    if context == 'callback_context':
        marker = '        assert(audible);'
        if source.count(marker) != 1:
            raise ValueError('unexpected musical rendering insertion point')
        helper += '''static void check_frame(){
    grimoire::PanelRaster expected;
    expected.begin(grimoire::capture_panel(engine,touch));
    std::array<std::uint16_t,grimoire::width*8+2> actual{};
    std::array<std::uint16_t,grimoire::width*8> reference{};
    for(int y=0;y<grimoire::height;y+=8){
        actual.front()=0xa55a;actual.back()=0x5aa5;
        assert(cyd_dma_stage_rows(y,8,actual.data()+1));
        assert(expected.render(y,8,reference.data()));
        assert(std::equal(reference.begin(),reference.end(),actual.begin()+1));
        assert(actual.front()==0xa55a && actual.back()==0x5aa5);
    }
    assert(!cyd_dma_stage_rows(grimoire::height,1,actual.data()+1));
}
'''
        source = source.replace(marker, marker + '\n        check_frame();', 1)
    return source.replace(include, '#include "main.cpp"', 1).replace(stop, 'supervised_stop(permit)').replace(entry, helper + entry, 1)


def run(stage, compiler):
    main = stage / 'project/main'
    for name, pin in PINS.items():
        require(main / name, pin)
    for name, pin in MOCK.items():
        require(ROOT / 'mock' / name, pin)
    with tempfile.TemporaryDirectory(prefix='p27-staged-tu-') as d:
        temp = pathlib.Path(d)
        for name, (pin, context, modes) in TESTS.items():
            test = temp / name
            test.write_text(adapt(require(ROOT / name, pin).decode(), context))
            exe = temp / 'witness'
            subprocess.run([compiler, '-DESP_PLATFORM', '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-pthread',
                            '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie',
                            '-I', str(main), '-I', str(main / 'consumer'), '-I', str(ROOT / 'mock'), str(test), '-o', str(exe)], check=True)
            for mode in modes:
                subprocess.run([str(exe)] + ([mode] if mode else []), check=True, timeout=30)
            print(compiler, name, 'staged actual-TU host PASS', flush=True)


if __name__ == '__main__':
    if len(sys.argv) != 3:
        raise SystemExit('usage: run_stage.py PREPARED_STAGE COMPILER')
    run(pathlib.Path(sys.argv[1]).resolve(), sys.argv[2])
