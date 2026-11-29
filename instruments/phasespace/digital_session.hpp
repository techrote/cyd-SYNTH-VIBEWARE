#pragma once
#include "core.hpp"
namespace phase {
// Single owner; digital specimens only, no DAC/I2S or worker task.
struct DigitalSession {
    static constexpr uint32_t maxGapUs=32000;
    Surface surface; Engine engine; Points points; Trace trace;
    uint32_t lastUs=0,fraction=0;
    unsigned peak=0;
    bool armed=false,awaitRelease=true,fault=false;
    void begin(uint32_t now){lastUs=now;}
    void silence(){surface.cancel();awaitRelease=true;peak=0;Point p;for(unsigned i=0;i<256&&points.pop(p);++i){}trace=Trace{};}
    void disarm(){if(armed){armed=false;silence();}}
    void latch(){if(!fault){fault=true;armed=false;fraction=0;silence();}}
    bool arm(){if(fault)return false;if(!armed){silence();armed=true;}return true;}
    void poll(bool down,int x,int y,uint32_t nowMs){
        if(fault||!armed)return;
        if(down&&(x<0||x>=int(width)||y<0||y>=int(height))){latch();return;}
        if(!down)awaitRelease=false;
        if(awaitRelease)return;
        const bool wasPanic=surface.c.panic;
        surface.touch(down,x,y);surface.tick(nowMs);
        if(!wasPanic&&surface.c.panic){peak=0;Point p;for(unsigned i=0;i<256&&points.pop(p);++i){}trace=Trace{};}
    }
    unsigned service(uint32_t now){
        const uint32_t elapsed=now-lastUs;lastUs=now;
        if(fault)return 0;
        if(elapsed>maxGapUs){latch();return 0;}
        const uint32_t scaled=elapsed*rate+fraction;
        const unsigned frames=scaled/1000000u;fraction=scaled%1000000u;
        if(!frames)return 0;
        int16_t pcm[block];peak=0;
        const uint32_t word=surface.c.pack()|(!armed?(1u<<23):0u);
        for(unsigned left=frames;left;){
            const unsigned n=std::min(left,block);
            engine.render(word,pcm,n,&points);trace.drain(points);
            for(unsigned i=0;i<n;++i){const int v=pcm[i];peak=std::max(peak,unsigned(v<0?-v:v));}
            left-=n;
        }
        return frames;
    }
};
}
