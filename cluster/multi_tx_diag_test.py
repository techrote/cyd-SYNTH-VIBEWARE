#!/usr/bin/env python3
"""Compile the proposed TX diagnostic with the exact adapter; mocked SDK only."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import tempfile

PINS = {
    'firmware/src/multi_main.cpp': '4cf291232ea8bd04db0cefd029c78ffd101835eb',
    'multi_field.hpp': '22ddbc723cd480a8634bc83d01971309930c07b3',
    'multi.hpp': '589006d5096720f874f019696d78e94e3488a788',
    'link.hpp': 'c782c5a24971920ef08f28c2c8971a1f038e62b9',
    'cluster.hpp': '59cbadad54211dda93258ce4cfb46a33f53f2932',
    'field_av.hpp': '51b156b326feafc13a0d6fbd241c88008ca7c115',
}
PRE = r'''
#include "multi_field.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace cluster;
unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)
struct Packet { Frame frame; unsigned slot; };
int token=0; auto rx=&token;
constexpr int pdTRUE=1, ESP_OK=0;
int xQueueSend(int*,const Packet*,int wait){ CHECK(wait==0); return pdTRUE; }
enum esp_now_send_status_t { ESP_NOW_SEND_SUCCESS, ESP_NOW_SEND_FAIL };
unsigned configured_nodes=2, round_robin=0;
std::array<std::array<uint8_t,6>,2> peers{{{{1,2,3,4,5,6}},{{7,8,9,10,11,12}}}};
std::array<Frame,2> outgoing{};
std::atomic<uint32_t> busy{0}, rejected{0}, dropped{0}, tx_fail{0};
int64_t clock_us=0;
int64_t esp_timer_get_time(){ return clock_us; }
struct MockSerial {
    char line[128]{};
    template<class... A> void printf(const char* fmt,A... a){
        auto n=std::snprintf(line,sizeof(line),fmt,a...); CHECK(n>0&&n<int(sizeof(line)));
    }
} Serial;
av::MultiField field;
void on_sent(const uint8_t*,esp_now_send_status_t);
enum class Outcome { pending, inline_success, inline_fail, refused };
Outcome outcome=Outcome::pending;
unsigned sends=0;
int esp_now_send(const uint8_t* mac,const uint8_t*,std::size_t size){
    CHECK(busy==1&&size<=max_frame); ++sends;
    if(outcome==Outcome::refused)return -1;
    if(outcome!=Outcome::pending)on_sent(mac,outcome==Outcome::inline_success?ESP_NOW_SEND_SUCCESS:ESP_NOW_SEND_FAIL);
    return ESP_OK;
}
'''
POST = r'''
void expect(unsigned outstanding,long long age,unsigned mask){
    const auto old_busy=busy.load(); const auto old_sends=sends;
    const auto old_fail=tx_fail.load(); const auto old_out=outgoing;
    tx_status(); char wanted[128];
    std::snprintf(wanted,sizeof(wanted),"tx_diag schema=1 outstanding=%u age_us=%lld queued_mask=%u\n",outstanding,age,mask);
    CHECK(std::strcmp(Serial.line,wanted)==0);
    CHECK(busy==old_busy&&sends==old_sends&&tx_fail==old_fail);
    for(unsigned i=0;i<2;++i)CHECK(outgoing[i].size==old_out[i].size&&outgoing[i].bytes==old_out[i].bytes);
}
void scenario(int64_t start,Outcome mode){
    clock_us=start; busy=0; tx_fail=0; sends=0; outgoing={}; round_robin=0; configured_nodes=2;
    outcome=mode; field=av::MultiField{}; field.configure(2,11,22);
    expect(0,0,0);
    CHECK(enqueue(0,frame(Kind::hello,11,0))&&enqueue(1,frame(Kind::hello,22,0)));
    expect(0,0,3); service_tx(); CHECK(sends==1);
    if(mode==Outcome::pending){
        expect(1,0,2);
        clock_us+=3000000; expect(1,3000000,2);
        clock_us+=int64_t(1)<<40; expect(1,3000000+(int64_t(1)<<40),2);
        service_tx(); CHECK(sends==1);
        local_command(); expect(1,3000000+(int64_t(1)<<40),0);
        on_sent(peers[0].data(),ESP_NOW_SEND_SUCCESS); expect(0,0,0);
        CHECK(enqueue(1,frame(Kind::hello,22,0))); service_tx(); CHECK(sends==2);
        clock_us+=23; expect(1,23,0);
        on_sent(peers[1].data(),ESP_NOW_SEND_FAIL); expect(0,0,0); CHECK(tx_fail==1);
    } else {
        expect(0,0,2); clock_us+=100; expect(0,0,2);
        CHECK(tx_fail==unsigned(mode!=Outcome::inline_success));
        outcome=Outcome::pending; service_tx(); CHECK(sends==2); expect(1,0,0);
        clock_us+=19; expect(1,19,0); on_sent(peers[1].data(),ESP_NOW_SEND_SUCCESS); expect(0,0,0);
    }
}
int main(){
    configured_nodes=0; expect(0,0,0); service_tx(); CHECK(!sends);
    for(int64_t start:{int64_t(0),int64_t(0xffffffff)-5,int64_t(1)<<45})
        for(auto mode:{Outcome::pending,Outcome::inline_success,Outcome::inline_fail,Outcome::refused})scenario(start,mode);
    std::printf("PASS %u checks; 12 TX diagnostic cases (mock SDK)\n",checks);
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
    stamp = 'int64_t tx_started_us=0;'
    local = re.findall(r'if\(!std::strcmp\(text,"local"\)\) \{([^\n]+)\}', src)
    if src.count(stamp) != 1 or len(local) != 1 or src.count('    tx_status();') != 1:
        raise ValueError('diagnostic or local command missing')
    code = PRE + stamp + '\n' + src[src.index('void on_receive('):src.index('bool configure(unsigned nodes)')]
    code += 'void local_command(){' + local[0] + '}\n' + POST
    with tempfile.TemporaryDirectory(prefix='tx diagnostic witness ') as tmp:
        cpp = Path(tmp) / 'witness.cpp'
        exe = Path(tmp) / 'witness'
        cpp.write_text(code, encoding='utf-8')
        flags = ['-std=c++17', '-Wall', '-Wextra', '-Werror', '-pedantic']
        flags += ['-O1', '-g', '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-no-pie'] if args.sanitize else ['-O2']
        subprocess.run([args.cxx, *flags, '-I', str(root), str(cpp), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    main()
