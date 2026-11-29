#pragma once
#include <atomic>
#include <array>
#include <cstddef>
#include <cstdint>
namespace cyd_dma {
// Single producer (DSP owner), single callback consumer. Single lifetime.
// Not an analog mute: a separate independent isolation interlock is required.
class Session {
public:
    static constexpr unsigned frames=128, descriptors=4, depth=4;
    using Block=std::array<std::uint8_t,frames>;
    static constexpr std::uint8_t midpoint=128;
    static constexpr std::uint8_t encode(std::int16_t x){return std::uint8_t((32768+std::int32_t(x)/2)>>8);}
private:
    static_assert(std::atomic<unsigned>::is_always_lock_free,"32-bit atomic required");
    std::array<Block,depth> queue_{};
    std::array<void*,descriptors> addresses_{};
    std::array<unsigned,descriptors> neutral_visits_{};
    Block neutral_{};
    unsigned next_slot_=0; // callback-owned; learn first complete descriptor ring
    std::atomic<unsigned> head_{0},tail_{0},state_{0},progress_{0};
    enum : unsigned { priming=0, ready=1, running=2, fault=3 };
public:
    Session(){neutral_.fill(midpoint);}
    Session(const Session&)=delete;
    bool failed()const{return state_.load(std::memory_order_acquire)==fault;}
    bool primed()const{return state_.load(std::memory_order_acquire)==ready;}
    bool is_running()const{return state_.load(std::memory_order_acquire)==running;}
    unsigned progress()const{return progress_.load(std::memory_order_acquire);}
    unsigned queued()const{return head_.load(std::memory_order_acquire)-tail_.load(std::memory_order_acquire);}
    void panic(){state_.store(fault,std::memory_order_release);}
    bool push(const std::int16_t* pcm){
        if(!pcm||failed())return false;
        auto h=head_.load(std::memory_order_relaxed);
        if(h-tail_.load(std::memory_order_acquire)>=depth)return false;
        auto& b=queue_[h%depth];
        for(unsigned i=0;i<frames;++i)b[i]=encode(pcm[i]);
        head_.store(h+1,std::memory_order_release);return true;
    }
    // Only the external supervisor may authorize after independent isolation,
    // stable neutral measurement, and fresh user action. No automatic retry.
    bool arm(bool physical_permit){
        unsigned expected=ready;
        return physical_permit&&queued()>=2&&state_.compare_exchange_strong(expected,running,std::memory_order_acq_rel);
    }
    // Called only from serialized DMA EOF callback. Writer must copy immediately
    // into exactly this completed buffer; no retaining pointers or retrying.
    template<class Write> void eof(void* address,std::size_t bytes,std::size_t converted,Write write){
        if(!address||bytes!=frames*2||converted!=bytes){panic();return;}
        unsigned slot=0;
        for(;slot<descriptors;++slot)if(addresses_[slot]==address||!addresses_[slot])break;
        if(slot==descriptors){panic();return;}
        // A repeated or skipped descriptor is not fresh DMA progress. Learn
        // the first ring by address, then require the same cyclic order.
        auto s=state_.load(std::memory_order_acquire);
        if(s!=fault&&slot!=next_slot_){panic();s=fault;}
        if(s==fault){
            // Refill only a validated address; never consume a queued block or
            // publish progress after a fault. External isolation is mandatory.
            addresses_[slot]=address;
            (void)write(address,bytes,neutral_.data(),frames);
            return;
        }
        addresses_[slot]=address;
        next_slot_=(next_slot_+1)%descriptors;
        auto t=tail_.load(std::memory_order_relaxed);
        const Block* b=&neutral_;
        if(s==running){
            if(t==head_.load(std::memory_order_acquire)){panic();s=fault;}
            else b=&queue_[t%depth];
        }
        if(state_.load(std::memory_order_acquire)==fault)b=&neutral_;
        if(!write(address,bytes,b->data(),frames)){panic();return;}
        if(b!=&neutral_)tail_.store(t+1,std::memory_order_release);
        if(s==priming){
            if(neutral_visits_[slot]<2)++neutral_visits_[slot];
            bool all=true;for(auto n:neutral_visits_)all=all&&n==2;
            if(all){unsigned expected=priming;state_.compare_exchange_strong(expected,ready,std::memory_order_acq_rel);}
        }
        if(!failed())progress_.fetch_add(1,std::memory_order_release);
    }
};
}
