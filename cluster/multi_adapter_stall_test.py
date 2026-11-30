#!/usr/bin/env python3
"""Withheld ESP-NOW callback witness; exact adapter and cores, modeled SDK only."""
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
using namespace cluster;
unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)
struct Packet { Frame frame; unsigned slot; };
std::deque<Packet> fifo;
int token=0; auto rx=&token;
constexpr int pdTRUE=1, ESP_OK=0;
enum esp_now_send_status_t { ESP_NOW_SEND_SUCCESS, ESP_NOW_SEND_FAIL };
unsigned configured_nodes=2, round_robin=0;
std::array<std::array<uint8_t,6>,2> peers{{{{1,2,3,4,5,6}},{{7,8,9,10,11,12}}}};
std::array<Frame,2> outgoing{};
std::atomic<uint32_t> busy{0}, rejected{0}, dropped{0}, tx_fail{0};
av::MultiField field;
bool configured=true, sdk_pending=false;
uint32_t now=0;
uint32_t millis(){return now;}
Packet last{}; unsigned sends=0;
int xQueueSend(int*,const Packet* p,int wait){
    CHECK(wait==0); if(fifo.size()==8)return 0; fifo.push_back(*p); return pdTRUE;
}
int xQueueReceive(int*,Packet* p,int wait){
    CHECK(wait==0); if(fifo.empty())return 0; *p=fifo.front(); fifo.pop_front(); return pdTRUE;
}
int esp_now_send(const uint8_t* mac,const uint8_t* data,std::size_t n){
    CHECK(!sdk_pending&&busy==1&&n<=max_frame);
    last.slot=std::memcmp(mac,peers[0].data(),6)?1:0;
    CHECK(!std::memcmp(mac,peers[last.slot].data(),6));
    last.frame.size=n; std::memcpy(last.frame.bytes.data(),data,n);
    ++sends; sdk_pending=true; return ESP_OK;
}
'''
POST = r'''
void done(esp_now_send_status_t status){
    CHECK(sdk_pending); sdk_pending=false; on_sent(peers[last.slot].data(),status);
}
void inject(unsigned slot,const Frame& f){on_receive(peers[slot].data(),f.bytes.data(),int(f.size));}
void scenario(bool wrap,bool failure){
    CHECK(!sdk_pending); fifo.clear(); outgoing={}; busy=0; rejected=0; dropped=0; tx_fail=0;
    round_robin=0; sends=0; field=av::MultiField{}; field.configure(2,11,22);
    const uint32_t start=wrap?0xffffff80u:0u; now=start;
    Worker a(11),b(22); av::Voice actual,reference;
    field.receive(0,a.receive(frame(Kind::hello,11,0)),now);
    field.receive(1,b.receive(frame(Kind::hello,22,0)),now);
    CHECK(field.ready(0)&&field.ready(1));
    field.tick(now,enqueue); guarded_service(); CHECK(sends==1&&sdk_pending&&busy==1);
    const auto stale=a.receive(last.frame); CHECK(last.slot==0&&stale.size);
    unsigned completed=0; Grid expected{};
    // Withhold the sole SDK completion for 3 seconds of modeled control time.
    // Toggle local/remote at each batch boundary, and inject old responses.
    for(unsigned t=1;t<=3000;++t){
        now=start+t;
        if(t==20 || (t%250==0 && (t/250)%2==0)) local_command();
        else if(t%250==0) remote_command();
        if(t%100==0) for(unsigned i=0;i<9;++i)inject(0,stale);
        drain(); field.gate(t%500<300); field.tick(now,enqueue,t<3000); guarded_service();
        CHECK(sends==1&&sdk_pending&&busy==1&&fifo.size()<=8);
        CHECK(outgoing[0].size<=max_frame&&outgoing[1].size<=max_frame);
        if(!field.remote_enabled())CHECK(!outgoing[0].size&&!outgoing[1].size);
        if(field.stats().batches!=completed){
            CHECK(field.stats().batches==completed+1); ++completed;
            CHECK(field.shown().seed==completed&&field.remote_cohorts()==0);
            expected=local_cohorts(cohorts(completed,32768,32768));
            CHECK(field.grid()==expected);
        }
        if(t%10==0){
            const auto word=av::controls(expected,t%500<300);
            CHECK(field.sound()==word);
            std::array<int16_t,128> x{},y{};
            actual.render(field.sound(),x.data(),x.size()); reference.render(word,y.data(),y.size());
            CHECK(x==y);
        }
    }
    CHECK(completed==12&&!field.pending()&&field.stats().local==24&&field.stats().remote==0);
    CHECK(dropped==30); // one drop per deliberately overfilled FIFO
    // Completion finally arrives; never clear busy or overlap sends ourselves.
    local_command(); drain(); remote_command(); done(failure?ESP_NOW_SEND_FAIL:ESP_NOW_SEND_SUCCESS);
    CHECK(!busy&&tx_fail==unsigned(failure));
    for(unsigned i=0;i<300 && !(field.ready(0)&&field.ready(1));++i){
        ++now; drain(); field.tick(now,enqueue,false); guarded_service();
        if(sdk_pending){const auto p=last; auto f=p.slot?b.receive(p.frame):a.receive(p.frame);
            if(f.size)inject(p.slot,f);
            done(ESP_NOW_SEND_SUCCESS);}
    }
    drain(); CHECK(field.ready(0)&&field.ready(1));
    now+=250; field.tick(now,enqueue); CHECK(field.pending());
    for(unsigned i=0;i<10 && field.pending();++i){
        guarded_service(); if(sdk_pending){const auto p=last; auto f=p.slot?b.receive(p.frame):a.receive(p.frame);
            if(f.size)inject(p.slot,f);
            done(ESP_NOW_SEND_SUCCESS);}
        drain(); ++now; field.tick(now,enqueue,false);
    }
    CHECK(!field.pending()&&field.remote_cohorts()==2&&field.stats().remote==2);
    CHECK(field.shown().seed==13&&field.grid()==local_cohorts(cohorts(13,32768,32768)));
}
int main(){
    for(bool wrap:{false,true})for(bool failure:{false,true})scenario(wrap,failure);
    std::printf("PASS %u checks; 48 local batches, 4 recovered remote batches; modeled 3s callback stalls\n",checks);
}
'''


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--sanitize', action='store_true')
    p.add_argument('--cxx', default='g++')
    args = p.parse_args()
    root = Path(__file__).resolve().parent
    for path, expected in PINS.items():
        raw = (root / path).read_bytes()
        if hashlib.sha1(f'blob {len(raw)}\0'.encode() + raw).hexdigest() != expected:
            raise SystemExit(f'raw source pin mismatch: {path}')
    src = (root / next(iter(PINS))).read_text(encoding='utf-8')
    adapter = src[src.index('void on_receive('):src.index('bool configure(unsigned nodes)')]
    def command(name):
        matches = re.findall(r'if\(!std::strcmp\(text,"' + name + r'"\)\) \{([^\n]+)\}', src)
        if len(matches) != 1:
            raise ValueError(f'command not unique: {name}')
        return f'void {name}_command(){{{matches[0]}}}\n'
    drain = re.search(r'for\(unsigned i=0;i<4;\+\+i\) \{\s+Packet p\{\};[^\n]+\n\s+field.receive\(p.slot,p.frame,millis\(\)\);\n\s+\}', src)
    guard = 'if(configured&&field.remote_enabled()) service_tx();'
    if drain is None or src.count(guard) != 1:
        raise ValueError('production loop path missing')
    code = PRE + adapter + command('local') + command('remote') + 'void drain(){' + drain[0] + '}\nvoid guarded_service(){' + guard + '}\n' + POST
    with tempfile.TemporaryDirectory(prefix='callback stall witness ') as tmp:
        cpp = Path(tmp) / 'witness.cpp'
        exe = Path(tmp) / 'witness'
        cpp.write_text(code, encoding='utf-8')
        flags = ['-std=c++17', '-Wall', '-Wextra', '-Werror', '-pedantic']
        flags += ['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-no-pie'] if args.sanitize else ['-O2']
        subprocess.run([args.cxx, *flags, '-I', str(root), str(cpp), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    main()
