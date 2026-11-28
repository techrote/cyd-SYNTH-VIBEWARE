#pragma once
#include "reaction_producer.hpp"

namespace cluster::spatial::sound {
// Cooperative wall-time diagnostic, not an ISR, DAC driver or sample clock.
// A late loop consumes at most one full queue plus the starvation witness;
// remaining elapsed samples are counted as skipped, never rendered in a burst.
template<class Sink> class DigitalClock {
    using P=Producer<Sink>;
    Sink sink_{};
    P producer_{sink_};
    uint32_t last_=0, fraction_=0;
    bool initialized_=false;
public:
    struct Meter {
        uint64_t ticks=0, skipped=0, nonmid=0;
        uint32_t digest=2166136261u, max_gap_us=0, faults=0, expired=0, blocks=0;
    } meter;
    bool armed()const{return producer_.armed();}
    uint32_t queued()const{return sink_.queued();}
    bool arm(uint32_t word,uint32_t now_ms){
        return initialized_&&producer_.arm(word,now_ms);
    }
    void mute(){producer_.mute();}
    bool refresh(uint32_t word,uint32_t now_ms){
        const bool was=armed();
        const bool ok=producer_.refresh(word,now_ms);
        if(was&&!ok)++meter.expired;
        return ok;
    }
    void service(uint32_t now_us,uint32_t now_ms){
        if(!initialized_){initialized_=true;last_=now_us;return;}
        const uint32_t gap=now_us-last_;last_=now_us;
        if(gap>meter.max_gap_us)meter.max_gap_us=gap;
        const uint64_t scaled=uint64_t(gap)*24u+fraction_;
        const uint32_t due=uint32_t(scaled/1000u);
        fraction_=uint32_t(scaled%1000u);
        constexpr uint32_t cap=Sink::prime+1;
        const uint32_t count=due>cap?cap:due;
        meter.skipped+=due-count;
        for(uint32_t i=0;i<count;++i){
            const uint8_t code=sink_.tick();
            ++meter.ticks;
            if(code!=Sink::midpoint)++meter.nonmid;
            meter.digest=(meter.digest^code)*16777619u;
        }
        const auto result=producer_.pump(now_ms);
        if(result==P::Result::fault)++meter.faults;
        if(result==P::Result::expired)++meter.expired;
        if(result==P::Result::queued||result==P::Result::started)++meter.blocks;
    }
};
}
