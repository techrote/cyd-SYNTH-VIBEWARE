#pragma once
#include "reaction_digital.hpp"
#include "checkpoint_meter_tx_test.hpp"
#include "checkpoint_meter_command_test.hpp"

// Called by the existing exact-pinned ClockSink fixture on every host.
template<class Sink,class Check> void digital_clock_test(Check check){
    checkpoint_meter_tx_test(check);
    checkpoint_meter_command_test(check);
    using namespace cluster::spatial::sound;
    DigitalClock<Sink> clock;
    Image image{};image.fill(200);
    const auto word=controls(image,0,true);
    check(!clock.arm(word,0),"digital clock requires time origin");
    clock.service(0xfffffff0u,0);
    check(clock.arm(word,0),"digital explicit arm");
    clock.service(0xfffffff0u,0);clock.service(0xfffffff0u,0);
    check(clock.queued()==256&&clock.meter.blocks==2,"digital prime");
    Voice reference;std::array<int16_t,128> pcm{};
    uint32_t expected=2166136261u;uint64_t nonmid=0;
    uint32_t now=0xfffffff0u;
    // Alternate fractional block periods: 128 samples per block
    //  on average, and 384 per 16 ms. Compare all consumed DAC codes.
    for(unsigned k=0;k<120;++k){
        const uint32_t gap=k%3u==2u?5334u:5333u;
        now+=gap;
        clock.service(now,(k+1u)*16u/3u);
        check(clock.refresh(word,(k+1u)*16u/3u),"digital fresh control");
        check(clock.armed()&&clock.queued()<=256&&clock.meter.faults==0,"digital sustained queue");
    }
    for(unsigned k=0;k<120;++k){
        reference.render(word,pcm.data(),pcm.size());
        for(auto sample:pcm){const auto code=Sink::encode(sample);expected=(expected^code)*16777619u;nonmid+=code!=128?1u:0u;}
    }
    check(clock.meter.ticks==15360&&clock.meter.skipped==0,"digital fractional clock exact across wrap");
    check(clock.meter.digest==expected&&clock.meter.nonmid==nonmid&&nonmid>0,"digital actual voice digest");
    now+=50000u;clock.service(now,690);
    check(clock.meter.faults==1&&!clock.armed()&&clock.meter.skipped==943,"digital bounded starvation, no catchup burst");
    check(clock.meter.max_gap_us==50000u&&!clock.arm(word,690),"digital fault requires flush");
    now+=1000u;clock.service(now,691);
    check(clock.arm(word,691),"digital deliberate rearm after flush");
    clock.service(now,691);clock.service(now,691);clock.mute();
    const auto old_nonmid=clock.meter.nonmid;
    now+=5000u;clock.service(now,696);
    check(clock.queued()==0&&clock.meter.nonmid==old_nonmid&&!clock.armed(),"digital mute discards queue");
}
