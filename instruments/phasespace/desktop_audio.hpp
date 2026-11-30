#pragma once
#include "core.hpp"
namespace phase {
// Windows-only, single UI producer. The emergency generation and control
// are published together, even if a later gesture clears the panic bit.
class DesktopIntent {
    std::atomic<uint64_t> state_{0};
    uint32_t generation_=0;
    bool panic_=false;
public:
    void publish(const Control& c) {
        if(c.panic&&!panic_)++generation_;
        panic_=c.panic;
        state_.store((uint64_t(generation_)<<32)|c.pack(),std::memory_order_release);
    }
    uint64_t load() const {return state_.load(std::memory_order_acquire);}
};
enum class PumpResult { Idle, Queued, Drained, Failed };
// Audio owner only; Backend supplies available(index), reset(), write(index).
// Checks at all queue boundaries; a concurrent panic inside a device write
// is contained by the following reset, not a claimed atomic hardware mute.
class DesktopPump {
    uint32_t seen_=0;
    bool failed_=false;
    template<class Backend> PumpResult sync(uint64_t state,Engine& engine,Backend& backend) {
        if(failed_)return PumpResult::Failed;
        const auto generation=uint32_t(state>>32);
        if(generation==seen_)return PumpResult::Idle;
        if(!backend.reset()){failed_=true;return PumpResult::Failed;}
        auto control=Control::decode(uint32_t(state));
        control.panic=true;control.gate=false;
        int16_t discarded=0;
        engine.render(control.pack(),&discarded,1);
        seen_=generation;
        return PumpResult::Drained;
    }
public:
    using Blocks=std::array<std::array<int16_t,block>,4>;
    template<class Backend> PumpResult step(const DesktopIntent& intent,Engine& engine,
            Points* points,Blocks& pcm,Backend& backend) {
        auto state=intent.load();
        auto result=sync(state,engine,backend);
        if(result!=PumpResult::Idle)return result;
        bool queued=false;
        for(unsigned i=0;i<pcm.size();++i) {
            if(!backend.available(i))continue;
            state=intent.load();
            result=sync(state,engine,backend);
            if(result!=PumpResult::Idle)return result;
            engine.render(uint32_t(state),pcm[i].data(),block,points);
            result=sync(intent.load(),engine,backend);
            if(result!=PumpResult::Idle)return result;
            if(!backend.write(i)){failed_=true;return PumpResult::Failed;}
            queued=true;
            result=sync(intent.load(),engine,backend);
            if(result!=PumpResult::Idle)return result;
        }
        return queued?PumpResult::Queued:PumpResult::Idle;
    }
};
}
