"""Execute actual staged target setup/loop/poll/present with SDK-contract mocks.

Not an ESP32 emulator, peripheral timing or analog-output witness.
"""
import argparse
from pathlib import Path
import subprocess
import tempfile

MOCK = r'''
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
constexpr int LOW=0,HIGH=1,INPUT_PULLUP=1,OUTPUT=2,width=320,height=240;
unsigned timeMs=0; bool held=false;
int digitalRead(int){return held?LOW:HIGH;}
void pinMode(int,int){} void digitalWrite(int,int){} void delay(int){}
unsigned millis(){return timeMs;}
struct Lcd {
    bool good=true; std::string label;
    bool init(){return good;} void setRotation(int){}
    int width(){return 320;} int height(){return 240;}
    void fillScreen(std::uint16_t){} void setTextColor(int){}
    void setCursor(int,int){} void print(const char* s){label=s;}
    void pushImage(int,int,int,int,std::uint16_t*){} void waitDMA(){}
} lcd;
struct TouchBus {void begin(int,int,int,int){}} touchBus;
struct Digitizer {
    bool good=true; unsigned reads=0;
    struct Point {int x,y,z;};
    bool begin(TouchBus&){return good;} void setRotation(int){}
    Point getPoint(){++reads;return {1000,2000,500};}
} digitizer;
int raw_axis(int v,int){return v;}
struct Sink {bool ack=false; mutable std::uint32_t ticks=0; bool acknowledged()const{return ack;} bool starved()const{return false;} std::uint32_t progress()const{return ++ticks;}} sink;
struct Life {
    unsigned starts=0,stops=0; bool active=false,fail=false,stopFail=false;
    bool live()const{return active;}
    bool start(){++starts;assert(!active);active=!fail;return active;}
    bool stop(){++stops;if(stopFail)return false;active=false;return true;}
} lifecycle;
struct Session {
    bool on=false; unsigned arms=0,disarms=0,fills=0,polls=0;
    bool armed()const{return on;}
    void arm(){assert(lifecycle.live()&&sink.acknowledged());++arms;on=true;}
    void disarm(){++disarms;on=false;}
    void fill(unsigned){assert(lifecycle.live());++fills;}
    void poll(bool,bool,int,int,unsigned){assert(lifecycle.live());++polls;}
} session;
struct Raster {bool render(int,int,std::uint16_t*){return true;}} raster;
std::array<std::uint16_t,1280> pixels{},transfer{};
struct Panel {
    bool good=true;unsigned calls=0;
    template<class S,class R,class Strip,class Label>
    bool step(unsigned,S& s,R&,Strip strip,Label label){
        ++calls; assert(strip(0,4));
        label(4,32,s.armed()?"Digital test only - no DAC":"BOOT to arm digital test");
        return good;
    }
} panelWork;
namespace {
bool ready=false,buttonReady=false;
unsigned buttonHistory=7;
std::uint32_t touchAt=0;
'''
TEST = r'''
void tick(bool down,unsigned n=1){held=down;while(n--){timeMs+=12;loop();}}
void reset(){
    ready=buttonReady=false;buttonHistory=7;touchAt=timeMs=0;held=false;
    lcd={};digitizer={};sink={};lifecycle={};session={};panelWork={};
}
int main(){
    reset(); setup(); assert(ready&&lifecycle.starts==0);
    tick(true,10); assert(lifecycle.starts==0&&session.fills==0&&digitizer.reads==0);
    assert(lcd.label=="BOOT to start DAC");
    tick(false,3);tick(true,2);tick(false,3);assert(lifecycle.starts==0);
    tick(true,3);assert(lifecycle.starts==1&&lifecycle.live()&&!session.armed());
    assert(lcd.label=="BOOT to arm - engineering");
    tick(true,10);assert(lifecycle.starts==1&&session.arms==0);
    tick(false,3);tick(true,3);assert(session.arms==0&&lifecycle.starts==1);
    sink.ack=true;tick(true,10);assert(session.arms==0);
    tick(false,3);tick(true,3);assert(session.arms==1&&session.armed());
    tick(false,3);tick(true,3);assert(!session.armed()&&session.disarms==1&&lifecycle.starts==1);
    panelWork.good=false;tick(false);assert(!ready&&!lifecycle.live()&&lifecycle.stops==1);
    const auto fills=session.fills;tick(true,10);assert(session.fills==fills&&lifecycle.starts==1);
    std::puts("PASS delayed start, debounce, held BOOT, missing acknowledgement, explicit arm/disarm, panel fault");
    reset();lifecycle.fail=true;setup();tick(false,3);tick(true,3);
    assert(!ready&&!lifecycle.live()&&lifecycle.starts==1&&session.fills==0&&session.arms==0);
    tick(false,3);tick(true,3);assert(lifecycle.starts==1&&session.fills==0);
    std::puts("PASS failed startup latches evaluator off without retry");
    reset();lcd.good=false;setup();tick(false,3);tick(true,3);
    assert(!ready&&lifecycle.starts==0&&session.fills==0);
    reset();digitizer.good=false;setup();tick(false,3);tick(true,3);
    assert(!ready&&lifecycle.starts==0&&session.fills==0);
    std::puts("PASS LCD and touch initialization failures do not activate DAC");
    reset();setup();tick(false,3);tick(true,3);
    const auto started=timeMs;
    assert(lifecycle.live()&&session.arms==0);
    timeMs=started+249;loop();assert(ready&&lifecycle.live());
    timeMs=started+250;loop();assert(!ready&&!lifecycle.live()&&lifecycle.stops==1);
    assert(session.fills==0&&session.polls==0&&session.disarms==1);
    const auto stalledFills=session.fills, stalledPolls=session.polls;
    sink.ack=true;tick(false,3);tick(true,3);
    assert(lifecycle.starts==1&&lifecycle.stops==1&&session.arms==0);
    assert(session.fills==stalledFills&&session.polls==stalledPolls);
    std::puts("PASS missing initial IRQ acknowledgement halts at deadline, no retry");
    reset();setup();timeMs=0xffffff00u;tick(false,3);tick(true,3);
    const auto wrapStart=timeMs;
    timeMs=wrapStart+249u;sink.ack=true;loop();assert(ready&&lifecycle.live());
    tick(false,3);tick(true,3);assert(session.arms==1&&session.armed());
    std::puts("PASS timely acknowledgement across millis wrap permits separate arm");
    reset();setup();timeMs=0xffffff00u;tick(false,3);tick(true,3);
    lifecycle.stopFail=true;
    timeMs+=250u;sink.ack=true;loop();assert(!ready&&lifecycle.stops==1&&session.arms==0);
    const auto failedFills=session.fills, failedPolls=session.polls;
    tick(false,3);tick(true,3);
    assert(lifecycle.starts==1&&lifecycle.stops==1&&session.arms==0);
    assert(session.fills==failedFills&&session.polls==failedPolls);
    std::puts("PASS late acknowledgement across wrap and uncertain stop latch evaluator off");
    reset();setup();tick(false,3);tick(true,3);sink.ack=true;tick(false,3);tick(true,3);
    assert(session.armed());
    // Model a real AudioOwner invalidation after arm; IRQ no longer acknowledges.
    sink.ack=false;tick(false);const auto pendingAt=timeMs;
    const auto pendingFills=session.fills,pendingPolls=session.polls;
    timeMs=pendingAt+249u;loop();assert(ready&&lifecycle.live());
    timeMs=pendingAt+250u;loop();assert(!ready&&!lifecycle.live()&&lifecycle.stops==1);
    assert(!session.armed()&&session.fills==pendingFills&&session.polls==pendingPolls);
    sink.ack=true;tick(false,3);tick(true,3);assert(lifecycle.starts==1&&lifecycle.stops==1&&session.arms==1);
    std::puts("PASS missing post-arm acknowledgement halts without retry");
    reset();setup();tick(false,3);tick(true,3);sink.ack=true;tick(false,3);tick(true,3);
    tick(false,3);tick(true,3);assert(!session.armed());
    timeMs=0xffffff80u;sink.ack=false;loop();const auto postWrap=timeMs;
    timeMs=postWrap+249u;sink.ack=true;loop();assert(ready&&lifecycle.live());
    tick(false,3);tick(true,3);assert(session.armed()&&session.arms==2);
    std::puts("PASS post-mute acknowledgement across wrap permits fresh arm");
    reset();setup();tick(false,3);tick(true,3);sink.ack=true;tick(false,3);tick(true,3);
    sink.ack=false;tick(false);const auto failedAt=timeMs;lifecycle.stopFail=true;
    timeMs=failedAt+250u;sink.ack=true;loop();assert(!ready&&lifecycle.stops==1&&!session.armed());
    tick(false,3);tick(true,3);assert(lifecycle.starts==1&&lifecycle.stops==1&&session.arms==1);
    std::puts("PASS late post-start acknowledgement with uncertain stop latches off");
}
'''


def main():
    p = argparse.ArgumentParser()
    p.add_argument('staged', type=Path)
    p.add_argument('--cxx', default='g++')
    p.add_argument('--sanitize', action='store_true')
    a = p.parse_args()
    s = a.staged.read_text(encoding='utf-8')
    start = 'bool clockPending=false;' if 'bool clockPending=false;' in s else 'void poll(std::uint32_t now){'
    if s.count(start) != 1 or s.count('void setup(){') != 1 or s.count('void loop(){') != 1:
        raise SystemExit('unexpected staged control source')
    with tempfile.TemporaryDirectory(prefix='p22 staged control ') as tmp:
        src = Path(tmp) / 'control.cpp'
        exe = Path(tmp) / 'control'
        src.write_text(MOCK + s[s.index(start):] + TEST, encoding='utf-8')
        flags = ['-std=c++17', '-Wall', '-Wextra', '-Werror']
        flags += ['-O1', '-g', '-fsanitize=address,undefined', '-fno-sanitize-recover=all'] if a.sanitize else ['-O2']
        subprocess.run([a.cxx, *flags, str(src), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == '__main__':
    main()
