#pragma once
#include "runtime.hpp"
namespace ecophon {
// Producer-side physical arming gate. A fault is sticky until reboot.
struct TargetGate {
    bool armed=false, releaseRequired=true, buttonReady=false, failed=false, contactActive=false;
    unsigned history=7;
    void stop(Input& in){armed=false;releaseRequired=true;contactActive=false;in.emergency();}
    void poll(Input& in,bool boot,bool down,int x,int y,uint32_t now,bool driverFault){
        history=((history<<1)|unsigned(boot))&7u;
        if(driverFault){if(!failed)stop(in);failed=true;}
        if(failed)return;
        if(history==0)buttonReady=true;
        if(history==7&&buttonReady){
            buttonReady=false;
            if(armed)stop(in);
            else {in.emergency();armed=true;releaseRequired=true;contactActive=false;}
            return;
        }
        if(!armed)return;
        if(boot||history!=0)return;
        if(!down){
            if(!releaseRequired&&!contactActive)return;
            if(in.submit(false,0,0,now)){releaseRequired=false;contactActive=false;}
            else if(contactActive)stop(in);
            return;
        }
        if(x<0||x>=320||y<0||y>=240||(x>=280&&y>=216)){stop(in);return;}
        if(releaseRequired)return;
        if(!in.submit(true,x,y,now))stop(in);else contactActive=true;
    }
};
// Candidate landscape transform, raw ADC range 200..3900. Physical calibration pending.
inline int touchAxis(int raw,int extent){return (std::clamp(raw,200,3900)-200)*(extent-1)/3700;}
inline uint16_t dacWord(int16_t v){return uint16_t((32768+int32_t(v)/2)&0xff00);}
// Single-owner digital evaluator; no driver or queued device audio.
struct DigitalSession {
    static constexpr uint32_t maxGapUs=32000;
    Input input;
    Runtime runtime;
    TargetGate gate;
    uint32_t lastUs=0,fraction=0;
    unsigned peak=0;
    bool fault=false;
    void begin(uint32_t nowUs){lastUs=nowUs;}
    void latch(uint32_t nowMs){
        fault=true;gate.poll(input,false,false,0,0,nowMs,true);
        input.emergency();runtime.pump(input,nowMs);fraction=0;peak=0;
    }
    void poll(bool boot,bool down,int x,int y,uint32_t nowMs){
        gate.poll(input,boot,down,x,y,nowMs,fault);
    }
    unsigned service(uint32_t nowUs,uint32_t nowMs){
        const uint32_t elapsed=nowUs-lastUs;lastUs=nowUs;
        if(fault)return 0;
        if(elapsed>maxGapUs){latch(nowMs);return 0;}
        const uint32_t scaled=elapsed*rate+fraction;
        const unsigned frames=scaled/1000000u;fraction=scaled%1000000u;
        runtime.pump(input,nowMs);peak=0;
        int16_t pcm[128];
        for(unsigned left=frames;left;){
            const unsigned n=std::min(left,128u);runtime.engine.render(pcm,n);
            for(unsigned i=0;i<n;++i){const int v=pcm[i];peak=std::max(peak,unsigned(v<0?-v:v));}
            left-=n;
        }
        return frames;
    }
};
}
