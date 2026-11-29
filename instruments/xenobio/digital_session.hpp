#pragma once
#include "runtime.hpp"
#include "target_input.hpp"
namespace xenobio {
// Single loop owner, digital specimens only. No physical audio backend.
class DigitalSession {
    Runtime runtime_;
    TargetInput gate_;
    uint32_t last_=0, fraction_=0;
    bool fault_=false;
    void flush(){int16_t unused=0;runtime_.render(&unused,0);}
public:
    static constexpr uint32_t maxGapUs=32000;
    unsigned peak=0;
    void begin(uint32_t now){last_=now;}
    bool armed() const{return gate_.armed();}
    bool fault() const{return fault_;}
    Engine snapshot(){return runtime_.snapshot();}
    void disarm(){gate_.disarm(runtime_.input);flush();peak=0;}
    void latch(){fault_=true;fraction_=0;disarm();}
    bool arm(){if(fault_)return false;gate_.arm(runtime_.input);flush();return true;}
    void poll(bool down,int x,int y){
        if(!armed()||fault_)return;
        if(down&&(x<0||x>=320||y<0||y>=240)){latch();return;}
        gate_.poll(runtime_.input,down,x,y);
        if(!armed()){flush();peak=0;}
    }
    unsigned service(uint32_t now){
        const uint32_t elapsed=now-last_;last_=now;
        if(fault_)return 0;
        if(elapsed>maxGapUs){latch();return 0;}
        const uint32_t scaled=elapsed*uint32_t(rate)+fraction_;
        const unsigned n=scaled/1000000u;fraction_=scaled%1000000u;
        if(!n)return 0;
        int16_t pcm[128];peak=0;
        for(unsigned left=n;left;){
            const unsigned count=std::min(left,128u);
            runtime_.render(pcm,count);
            for(unsigned i=0;i<count;++i){const int v=pcm[i];peak=std::max(peak,unsigned(v<0?-v:v));}
            left-=count;
        }
        return n;
    }
};
}
