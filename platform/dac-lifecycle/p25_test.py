"""Execute the staged target control against SDK-contract mocks and real ClockSink ticks."""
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
    struct Point {int x,y,z;};
    Point getPoint(){return {1000,2000,500};}
} digitizer;
int raw_axis(int v,int){return v;}
struct Sink {
    bool ack=false;
    cyd_platform::ClockSink real;
    bool acknowledged()const{return ack;}
    bool starved()const{return real.starved();}
    std::uint32_t progress()const{return real.progress();}
} sink;
struct Life {
    unsigned starts=0,stops=0; bool active=false,stopFail=false;
    bool live()const{return active;}
    bool start(){++starts;active=true;return true;}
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
    template<class S,class R,class Strip,class Label>
    bool step(unsigned,S&,R&,Strip strip,Label label){
        assert(strip(0,4)); label(4,32,"BOOT to arm digital test");return true;
    }
} panelWork;
namespace {
bool ready=false,buttonReady=false;
unsigned buttonHistory=7;
std::uint32_t touchAt=0;
'''
TEST = r'''
void tick(bool down,unsigned n=1){held=down;while(n--){timeMs+=12;sink.real.tick();loop();}}
void start(bool armed){
    setup();tick(false,3);tick(true,3);assert(lifecycle.live());
    sink.ack=true;tick(false,3);if(armed)tick(true,3);
    assert(session.armed()==armed);
}
int main(int argc,char**argv){
    assert(argc==2);const std::string mode=argv[1];
    if(mode=="sink"){
        cyd_platform::ClockSink s;std::array<std::int16_t,128> pcm{};pcm.fill(16384);
        assert(s.progress()==0);assert(s.tick()==128&&s.progress()==1);
        s.invalidate();assert(!s.acknowledged());assert(s.tick()==128&&s.progress()==2&&s.acknowledged());
        assert(s.push(pcm.data())&&s.push(pcm.data())&&s.start());
        for(unsigned i=0;i<256;++i)assert(s.tick()==160&&s.progress()==i+3);
        assert(s.tick()==128&&s.faulted()&&s.progress()==259);
        assert(s.tick()==128&&s.progress()==260);
        static_assert(sizeof(cyd_platform::ClockSink)==544,"P25 expected sink layout");
    }else if(mode=="idle"||mode=="armed"||mode=="wrap"||mode=="late"||mode=="failed-stop"){
        if(mode=="wrap")timeMs=0xffffff00u;
        start(mode!="idle");const auto at=timeMs;
        timeMs=at+249u;loop();assert(ready&&lifecycle.live());
        if(mode=="late")sink.real.tick();
        if(mode=="failed-stop")lifecycle.stopFail=true;
        const auto fills=session.fills,polls=session.polls;
        timeMs=at+250u;loop();assert(!ready&&lifecycle.stops==1&&!session.armed());
        tick(false,3);tick(true,3);assert(lifecycle.starts==1&&lifecycle.stops==1);
        assert(session.fills==fills&&session.polls==polls);
    }else if(mode=="healthy"){
        start(true);for(int i=0;i<1000;++i)tick(false);
        assert(ready&&lifecycle.live()&&session.armed()&&lifecycle.stops==0);
    }else if(mode=="pending"){
        start(true);sink.ack=false;tick(false);const auto at=timeMs;
        // Progress without acknowledgement must not renew the epoch deadline.
        timeMs=at+249u;sink.real.tick();loop();assert(ready);
        timeMs=at+250u;sink.real.tick();loop();assert(!ready&&lifecycle.stops==1&&!session.armed());
    }else assert(false);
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
    with tempfile.TemporaryDirectory(prefix='p25 staged control ') as tmp:
        src=Path(tmp)/'control.cpp';exe=Path(tmp)/'control'
        src.write_text(MOCK+s[s.index(anchor):]+TEST,encoding='utf-8')
        flags=['-std=c++17','-Wall','-Wextra','-Werror']
        flags+=['-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=all'] if a.sanitize else ['-O2']
        subprocess.run([a.cxx,*flags,'-I',str(Path(__file__).resolve().parent),str(src),'-o',str(exe)],check=True)
        for mode in (['armed'] if a.negative else ['sink','idle','armed','wrap','late','failed-stop','healthy','pending']):
            subprocess.run([str(exe),mode],check=True)


if __name__=='__main__':
    main()
