#include "audio_owner.hpp"
#include "clock_sink.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace grimoire;
using Sink=cyd_platform::ClockSink;
// Deterministic discrete-event schedule, NOT target timings. One tick per
// simulated sample; strip/label costs and loop delay are chosen inputs.
struct Run {
    Sink sink, controlSink;
    AudioOwner<Sink> owner{sink}, control{controlSink};
    PanelWork panel;
    PanelRaster raster, controlRaster;
    std::array<std::uint16_t,width*4> pixels{}, expected{};
    std::uint64_t t=0, codes=0, nonneutral=0, pixelsCompared=0;
    unsigned strips=0, labels=0, frames=0, low=512;
    unsigned maxGap=0;
    void tick(unsigned n){
        for(unsigned i=0;i<n;++i){
            const auto v=sink.tick();assert(v==controlSink.tick());
            ++codes;nonneutral+=v!=Sink::midpoint;++t;
            if(owner.armed()&&sink.queued()>0)low=std::min(low,sink.queued());
        }
        maxGap=std::max(maxGap,n);
    }
    std::uint32_t now()const{return std::uint32_t(t/24);}
    void fill(){assert(owner.fill(now())==control.fill(now()));}
    void poll(bool down,int x,int y){owner.poll(true,down,x,y,now());control.poll(true,down,x,y,now());}
    void start(){
        tick(1);assert(owner.arm()&&control.arm());tick(1);
        poll(false,0,0);poll(true,180,100);fill();fill();fill();
        assert(sink.queued()==384&&controlSink.queued()==384);
    }
    void loop(unsigned stripCost,unsigned labelCost){
        start();std::uint64_t nextPoll=0;
        while(t<240000){
            if(t>=nextPoll){poll(true,20+int((t/24)%280),45+int((t/24)%150));nextPoll=t+288;}
            fill();unsigned operations=0;
            assert(panel.step(now(),owner,raster,[&](int y,int n){
                ++operations;assert(y==int(strips)*4&&n==4&&labels==0);
                if(y==0)controlRaster.begin(control.frame());
                assert(raster.render(y,n,pixels.data())&&controlRaster.render(y,n,expected.data()));
                assert(pixels==expected);pixelsCompared+=pixels.size();++strips;
                tick(stripCost);return true;
            },[&](int x,int y,const char* value){
                ++operations;assert(strips==60&&labels<12);
                const char* names[]={"Amber","Iron","Abyss","Orbit","Panic","Ribbon","Crown","Pendulum","Sketch","Forward","Speed 1","Digital test only - no DAC"};
                assert(std::strcmp(value,names[labels])==0);
                if(labels<5)assert(x==int(labels)*64+2&&y==8);
                else if(labels<11)assert(x==int(labels-5)*width/6+2&&y==215);
                else assert(x==4&&y==32);
                if(++labels==12){++frames;labels=0;strips=0;}
                tick(labelCost);
            }));
            assert(operations<=1);fill();tick(24); // synthetic delay(1)
            assert(!sink.faulted()&&!controlSink.faulted()&&owner.armed());
        }
        assert(frames>0&&nonneutral>100000&&pixelsCompared>=std::uint64_t(frames)*width*height);
        const auto before=nonneutral;
        poll(true,300,10);tick(384);assert(nonneutral==before); // panic, flush queued data
        assert(sink.queued()==0&&!sink.faulted());
        std::printf("PASS strip_ticks=%u label_ticks=%u codes=%llu nonneutral=%llu frames=%u pixels=%llu max_segment_ticks=%u min_nonempty_queue=%u\n",stripCost,labelCost,(unsigned long long)codes,(unsigned long long)nonneutral,frames,(unsigned long long)pixelsCompared,maxGap,low);
    }
};
int main(){
    Run normal;normal.loop(13,24); // 0.542 ms strip; chosen 1 ms label
    Run heavy;heavy.loop(48,72); // chosen 2 ms strip / 3 ms label
    Run overrun;overrun.start();overrun.tick(385);assert(overrun.sink.faulted());
    overrun.fill();assert(!overrun.owner.armed());overrun.tick(1);
    assert(!overrun.sink.faulted()&&overrun.sink.queued()==0);
    std::puts("PASS intentional 385-tick service gap detected and disarmed");
}
