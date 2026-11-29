"""Exercise the staged control and real sink; no peripheral emulation."""
import argparse
from pathlib import Path
import subprocess
import tempfile

MOCK = r'''
#include "clock_sink.hpp"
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
    bool init(){return true;} void setRotation(int){}
    int width(){return 320;} int height(){return 240;}
    void fillScreen(std::uint16_t){} void setTextColor(int){}
    void setCursor(int,int){} void print(const char*){}
    void pushImage(int,int,int,int,std::uint16_t*){} void waitDMA(){}
} lcd;
struct TouchBus {void begin(int,int,int,int){}} touchBus;
struct Digitizer {
    bool begin(TouchBus&){return true;} void setRotation(int){}
    struct Point {int x,y,z;}; Point getPoint(){return {1000,2000,500};}
} digitizer;
int raw_axis(int v,int){return v;}
cyd_platform::ClockSink sink;
void starveAndFlush(){
    std::array<std::int16_t,128> pcm{};pcm.fill(16384);
    assert(sink.acknowledged()&&!sink.faulted()&&!sink.starved());
    assert(sink.push(pcm.data())&&sink.push(pcm.data())&&sink.start());
    for(unsigned i=0;i<256;++i)assert(sink.tick()==160);
    assert(sink.tick()==128&&sink.faulted()&&sink.starved());
    sink.invalidate();assert(sink.tick()==128&&sink.acknowledged());
    assert(!sink.faulted()&&sink.starved());
}
struct Life {
    unsigned starts=0,stops=0; bool active=false,stopFail=false;
    bool live()const{return active;}
    bool start(){++starts;active=true;return true;}
    bool stop(){++stops;if(stopFail)return false;active=false;return true;}
} lifecycle;
struct Session {
    bool on=false,inject=false; unsigned arms=0,disarms=0,fills=0,polls=0;
    bool armed()const{return on;}
    void arm(){assert(lifecycle.live()&&sink.acknowledged());++arms;on=true;}
    void disarm(){++disarms;on=false;sink.invalidate();}
    void fill(unsigned){assert(lifecycle.live());++fills;if(inject){inject=false;starveAndFlush();}}
    void poll(bool,bool,int,int,unsigned){assert(lifecycle.live());++polls;}
} session;
struct Raster {bool render(int,int,std::uint16_t*){return true;}} raster;
std::array<std::uint16_t,1280> pixels{},transfer{};
struct Panel {
    bool inject=false; unsigned calls=0;
    template<class S,class R,class Strip,class Label>
    bool step(unsigned,S&,R&,Strip strip,Label label){
        ++calls;assert(strip(0,4));label(4,32,"BOOT to arm digital test");
        if(inject){inject=false;starveAndFlush();}return true;
    }
} panelWork;
namespace {
bool ready=false,buttonReady=false;
unsigned buttonHistory=7;
std::uint32_t touchAt=0;
'''
TEST = r'''
void tick(bool down,unsigned n=1){held=down;while(n--){timeMs+=12;sink.tick();loop();}}
int main(int argc,char**argv){
    assert(argc==2);const std::string mode=argv[1];
    setup();tick(false,3);tick(true,3);tick(false,3);tick(true,3);
    assert(ready&&lifecycle.live()&&session.armed());
    static_assert(sizeof(cyd_platform::ClockSink)==544,"sink layout unchanged");
    if(mode=="healthy"){
        tick(false,1000);assert(ready&&lifecycle.live()&&session.armed()&&!sink.starved());
    }else{
        const auto before=panelWork.calls;
        if(mode=="pre"||mode=="failed-stop")starveAndFlush();
        else if(mode=="fill")session.inject=true;
        else if(mode=="display")panelWork.inject=true;
        else assert(false);
        lifecycle.stopFail=mode=="failed-stop";
        tick(false);
        assert(!ready&&!session.armed()&&lifecycle.stops==1&&sink.starved());
        assert(panelWork.calls==before+(mode=="display"?1u:0u));
        const auto fills=session.fills,polls=session.polls,frames=panelWork.calls;
        tick(false,3);tick(true,3);
        assert(lifecycle.starts==1&&lifecycle.stops==1&&session.arms==1);
        assert(session.fills==fills&&session.polls==polls&&panelWork.calls==frames);
    }
    std::printf("PASS %s\n",mode.c_str());
}
'''


def main():
    p=argparse.ArgumentParser()
    p.add_argument('staged',type=Path)
    p.add_argument('--cxx',default='g++')
    p.add_argument('--sanitize',action='store_true')
    p.add_argument('--negative',action='store_true')
    a=p.parse_args()
    s=a.staged.read_text(encoding='utf-8')
    anchor='bool clockPending=false;'
    if s.count(anchor)!=1 or s.count('void setup(){')!=1 or s.count('void loop(){')!=1:
        raise SystemExit('unexpected staged control source')
    with tempfile.TemporaryDirectory(prefix='p26 staged control ') as tmp:
        src=Path(tmp)/'control.cpp';exe=Path(tmp)/'control'
        src.write_text(MOCK+s[s.index(anchor):]+TEST,encoding='utf-8')
        flags=['-std=c++17','-Wall','-Wextra','-Werror']
        flags+=['-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all'] if a.sanitize else ['-O2']
        subprocess.run([a.cxx,*flags,'-I',str(Path(__file__).resolve().parent),str(src),'-o',str(exe)],check=True)
        for mode in (['pre'] if a.negative else ['pre','fill','display','failed-stop','healthy']):
            subprocess.run([str(exe),mode],check=True)


if __name__=='__main__':
    main()
