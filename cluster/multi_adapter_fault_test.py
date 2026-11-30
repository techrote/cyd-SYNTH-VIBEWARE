#!/usr/bin/env python3
"""Native mock-SDK witness for the actual multi_main adapter, not RF/RTOS evidence.
Run: python multi_adapter_fault_test.py [--sanitize] [--cxx g++]
Extracts exact production functions/command bodies; fails closed on source drift.
"""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile

PINS = {
    'firmware/src/multi_main.cpp': 'dfaff82a04cbb79430070df9c5857f6fdeaa111e',
    'multi_field.hpp': '22ddbc723cd480a8634bc83d01971309930c07b3',
    'multi.hpp': '589006d5096720f874f019696d78e94e3488a788',
    'link.hpp': 'b6405ea1384219cba50918421c40581731e8a2f2',
    'cluster.hpp': '59cbadad54211dda93258ce4cfb46a33f53f2932',
    'field_av.hpp': '51b156b326feafc13a0d6fbd241c88008ca7c115',
}

PRE = r'''
#include "multi_field.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <vector>
using namespace cluster;
unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)
struct Packet { Frame frame; unsigned slot; };
std::deque<Packet> fifo;
int queue_token=0;
auto rx=&queue_token;
constexpr int pdTRUE=1;
constexpr int ESP_OK=0;
enum esp_now_send_status_t { ESP_NOW_SEND_SUCCESS, ESP_NOW_SEND_FAIL };
unsigned configured_nodes=2, round_robin=0;
std::array<std::array<uint8_t,6>,2> peers{{{{1,2,3,4,5,6}},{{7,8,9,10,11,12}}}};
std::array<Frame,2> outgoing{};
std::atomic<uint32_t> busy{0}, rejected{0}, dropped{0}, tx_fail{0};
av::MultiField field;
bool configured=true, sdk_pending=false, sdk_error=false;
uint32_t now=0;
uint32_t millis() {return now;}
std::vector<Packet> sent;
int xQueueSend(int*,const Packet* p,int wait) {
    CHECK(wait==0); if(fifo.size()==8) return 0; fifo.push_back(*p); return pdTRUE;
}
int xQueueReceive(int*,Packet* p,int wait) {
    CHECK(wait==0); if(fifo.empty()) return 0; *p=fifo.front(); fifo.pop_front(); return pdTRUE;
}
int esp_now_send(const uint8_t* mac,const uint8_t* data,std::size_t n) {
    CHECK(!sdk_pending); CHECK(busy.load()==1); CHECK(n<=max_frame);
    const unsigned slot=std::memcmp(mac,peers[0].data(),6)?1:0;
    CHECK(!std::memcmp(mac,peers[slot].data(),6));
    if(sdk_error) return -1;
    Packet p{}; p.slot=slot; p.frame.size=n; std::memcpy(p.frame.bytes.data(),data,n);
    sent.push_back(p); sdk_pending=true; return ESP_OK;
}
'''

POST = r'''
void done(esp_now_send_status_t status=ESP_NOW_SEND_SUCCESS) {
    CHECK(sdk_pending); sdk_pending=false; on_sent(peers[sent.back().slot].data(),status);
}
void inject(unsigned slot,const Frame& f) {
    on_receive(peers[slot].data(),f.bytes.data(),int(f.size));
}
void reset() {
    CHECK(!sdk_pending); fifo.clear(); sent.clear(); outgoing={}; busy=0;
    rejected=0; dropped=0; tx_fail=0; round_robin=0; now=0; sdk_error=false;
    field=av::MultiField{}; field.configure(2,11,22);
}
void scenario(bool failure,bool wrap) {
    reset(); if(wrap) now=0xfffffff0u;
    Worker a(11),b(22);
    // Negotiate peers using the real codec, then allow a normal remote batch.
    field.receive(0,a.receive(frame(Kind::hello,11,0)),now);
    field.receive(1,b.receive(frame(Kind::hello,22,0)),now);
    CHECK(field.ready(0)&&field.ready(1));
    field.tick(now,enqueue); CHECK(field.pending());
    CHECK(outgoing[0].size&&outgoing[1].size);
    guarded_service(); CHECK(sent.size()==1&&busy==1&&sdk_pending);
    CHECK(sent[0].slot==0&&outgoing[0].size==0&&outgoing[1].size);
    const auto stale=a.receive(sent[0].frame); CHECK(stale.size);
    // Eight old results fill the actual adapter's modeled RX queue.
    for(unsigned i=0;i<9;++i) inject(0,stale);
    CHECK(fifo.size()==8&&dropped==1);
    local_command(); CHECK(!field.remote_enabled()); CHECK(!outgoing[0].size&&!outgoing[1].size);
    CHECK(busy==1&&sdk_pending); // never clear an outstanding SDK send early
    drain(); CHECK(fifo.size()==4); field.tick(++now,enqueue);
    CHECK(!field.pending()&&field.remote_cohorts()==0);
    CHECK(field.grid()==local_cohorts(cohorts(1,32768,32768)));
    CHECK(field.stats().local==2&&field.stats().remote==0);
    guarded_service(); CHECK(sent.size()==1);
    remote_command(); CHECK(field.remote_enabled());
    drain(); CHECK(fifo.empty()); // old result must not negotiate a peer
    CHECK(!field.ready(0)&&!field.ready(1));
    field.tick(++now,enqueue,false); CHECK(outgoing[0].size&&outgoing[1].size);
    guarded_service(); CHECK(sent.size()==1&&busy==1); // old callback still owns radio
    done(failure?ESP_NOW_SEND_FAIL:ESP_NOW_SEND_SUCCESS);
    CHECK(busy==0&&tx_fail==unsigned(failure));
    guarded_service(); CHECK(sent.size()==2&&sent.back().slot==1); // RR preserved
    auto ready=b.receive(sent.back().frame); CHECK(ready.size); inject(1,ready); done();
    guarded_service(); CHECK(sent.size()==3&&sent.back().slot==0);
    ready=a.receive(sent.back().frame); CHECK(ready.size); inject(0,ready); done();
    drain(); CHECK(field.ready(0)&&field.ready(1));
    // New batch may complete remotely; stale prior result must not finish it.
    now+=250; field.tick(now,enqueue); CHECK(field.pending());
    inject(0,stale); drain(); CHECK(field.pending());
    for(unsigned i=0;i<2;++i) {
        guarded_service(); CHECK(sdk_pending);
        const auto p=sent.back(); const auto result=p.slot?b.receive(p.frame):a.receive(p.frame);
        CHECK(result.size); inject(p.slot,result); done(); drain();
    }
    CHECK(!field.pending()&&field.remote_cohorts()==2);
    CHECK(field.grid()==local_cohorts(cohorts(2,32768,32768)));
    CHECK(field.stats().remote==2&&field.stats().local==2);
}
void adapter_errors() {
    reset(); const auto hello=frame(Kind::hello,11,0);
    volatile unsigned bad_slot=2; CHECK(!enqueue(bad_slot,hello)&&!enqueue(0,Frame{}));
    CHECK(enqueue(0,hello)&&!enqueue(0,hello)&&enqueue(1,hello));
    sdk_error=true; guarded_service(); CHECK(!busy&&!sdk_pending&&tx_fail==1&&sent.empty());
    CHECK(!outgoing[0].size&&outgoing[1].size);
    sdk_error=false; guarded_service(); CHECK(sdk_pending&&sent.back().slot==1); done();
    const uint8_t other[6]={0};
    on_receive(other,hello.bytes.data(),int(hello.size));
    on_receive(nullptr,hello.bytes.data(),int(hello.size));
    on_receive(peers[0].data(),nullptr,int(hello.size));
    on_receive(peers[0].data(),hello.bytes.data(),int(header)-1);
    on_receive(peers[0].data(),hello.bytes.data(),int(max_frame)+1);
    CHECK(rejected==5&&fifo.empty());
}
int main() {
    for(bool failure:{false,true}) for(bool wrap:{false,true}) scenario(failure,wrap);
    adapter_errors(); std::printf("PASS %u checks (4 cancellation/rejoin scenarios + adapter errors)\n",checks);
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sanitize', action='store_true')
    parser.add_argument('--cxx', default='g++')
    args = parser.parse_args()
    root = Path(__file__).resolve().parent
    for name, sha in PINS.items():
        raw = (root / name).read_bytes()
        actual = hashlib.sha1(f'blob {len(raw)}\0'.encode() + raw).hexdigest()
        if actual != sha:
            raise SystemExit(f'raw source pin mismatch: {name}: {actual}')
    src = (root / next(iter(PINS))).read_text(encoding='utf-8')
    adapter = src[src.index('void on_receive('):src.index('bool configure(unsigned nodes)')]
    def command(name):
        match = re.search(r'if\(!std::strcmp\(text,"' + name + r'"\)\) \{([^\n]+)\}', src)
        if not match:
            raise ValueError(f'command missing: {name}')
        return 'void ' + name + '_command() {' + match[1] + '}\n'
    drain = re.search(r'for\(unsigned i=0;i<4;\+\+i\) \{\s+Packet p\{\};[^\n]+\n\s+field.receive\(p.slot,p.frame,millis\(\)\);\n\s+\}', src)
    guard = 'if(configured&&field.remote_enabled()) service_tx();'
    if drain is None or src.count(guard) != 1:
        raise ValueError('production loop path missing')
    code = PRE + adapter + command('local') + command('remote') + 'void drain(){' + drain[0] + '}\nvoid guarded_service(){' + guard + '}\n' + POST
    with tempfile.TemporaryDirectory(prefix='multi adapter witness ') as tmp:
        cpp = Path(tmp) / 'witness.cpp'
        exe = Path(tmp) / 'witness'
        cpp.write_text(code, encoding='utf-8')
        flags = ['-std=c++17', '-Wall', '-Wextra', '-Werror', '-pedantic']
        flags += ['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-no-pie'] if args.sanitize else ['-O2']
        subprocess.run([args.cxx, *flags, '-I', str(root), str(cpp), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    main()
