#pragma once
#include "core.hpp"
namespace gridseq {
// Single UI writer. The outer sequence binds the independent emergency
// generation to the existing multiword Control exchange.
class DesktopIntent {
    Exchange exchange_;
    std::atomic<uint32_t> sequence_{0}, generation_{0};
    unsigned epoch_=0;
    bool playing_=false;
public:
    void publish(const Control& c) {
        sequence_.fetch_add(1);
        if(c.epoch!=epoch_ && (playing_ || !c.play))generation_.fetch_add(1);
        epoch_=c.epoch;playing_=c.play;
        exchange_.publish(c);
        sequence_.fetch_add(1);
    }
    uint32_t generation()const {return generation_.load();}
    bool read(Control& c,uint32_t& generation)const {
        const auto s=sequence_.load();if(s&1u)return false;
        const auto g=generation_.load();Control next;
        if(!exchange_.read(next)||s!=sequence_.load())return false;
        c=next;generation=g;return true;
    }
};
enum class PumpResult { Idle, Queued, Drained, Failed };
class DesktopPump {
    uint32_t seen_=0;
    bool failed_=false;
    template<class Backend> PumpResult sync(uint32_t generation,Control c,Engine& engine,
            std::atomic<uint32_t>* head,Backend& backend) {
        if(generation==seen_)return PumpResult::Idle;
        if(!backend.reset()){failed_=true;return PumpResult::Failed;}
        c.play=false;int16_t discarded=0;engine.render(c,&discarded,1,head);
        seen_=generation;return PumpResult::Drained;
    }
public:
    using Blocks=std::array<std::array<int16_t,block>,4>;
    template<class Backend> PumpResult step(const DesktopIntent& intent,Engine& engine,
            std::atomic<uint32_t>* head,Blocks& pcm,Backend& backend) {
        if(failed_)return PumpResult::Failed;
        Control c;uint32_t generation=0;
        if(!intent.read(c,generation))return PumpResult::Idle;
        auto result=sync(generation,c,engine,head,backend);
        if(result!=PumpResult::Idle)return result;
        bool queued=false;
        for(unsigned i=0;i<pcm.size();++i) {
            if(!backend.available(i))continue;
            if(!intent.read(c,generation))return PumpResult::Idle;
            result=sync(generation,c,engine,head,backend);
            if(result!=PumpResult::Idle)return result;
            engine.render(c,pcm[i].data(),block,head);
            result=sync(intent.generation(),c,engine,head,backend);
            if(result!=PumpResult::Idle)return result;
            if(!backend.write(i)){failed_=true;return PumpResult::Failed;}
            queued=true;
            result=sync(intent.generation(),c,engine,head,backend);
            if(result!=PumpResult::Idle)return result;
        }
        return queued?PumpResult::Queued:PumpResult::Idle;
    }
};
}
