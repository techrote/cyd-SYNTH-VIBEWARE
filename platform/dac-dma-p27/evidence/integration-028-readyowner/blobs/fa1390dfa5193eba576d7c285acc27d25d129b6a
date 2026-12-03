#pragma once
#include <atomic>
#include <array>
#include <cstddef>
#include <cstdint>
#if defined(ESP_PLATFORM)
#define CYD_DMA_ISR_INLINE inline __attribute__((always_inline))
#else
#define CYD_DMA_ISR_INLINE inline
#endif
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
    enum : unsigned { priming=0, ready=1, running=2, fault=3, draining=4, mask=7 };
    // Callback admission is distinct from session fault/musical mute.
    // Close never waits; ACTIVE remains set until the admitted callback exits.
    enum : unsigned { callback_active=1, callback_closed=2 };
    std::atomic<unsigned> callback_gate_{0};
    unsigned drain_token_=0, drain_count_=0; // callback only
    std::atomic<unsigned> running_progress_{0}, arm_progress_{0};
    static CYD_DMA_ISR_INLINE unsigned phase(unsigned s){return s&mask;}
public:
    Session(){neutral_.fill(midpoint);}
    Session(const Session&)=delete;
    CYD_DMA_ISR_INLINE bool failed()const{return phase(state_.load(std::memory_order_acquire))==fault;}
    bool primed()const{return phase(state_.load(std::memory_order_acquire))==ready;}
    bool is_running()const{return phase(state_.load(std::memory_order_acquire))==running;}
    bool starting()const{return phase(state_.load(std::memory_order_acquire))==priming;}
    unsigned generation()const{return state_.load(std::memory_order_acquire)>>3;}
    // Single coherent snapshot; zero denotes no ready authorization. Capture
    // BEFORE starting acquisition, not at delivery/dequeue. A scan spanning
    // the transition into ready must not authorize a fresh gesture.
    unsigned ready_stamp()const{
        auto s=state_.load(std::memory_order_acquire);
        return phase(s)==ready?s:0u;
    }
    unsigned running_progress()const{return running_progress_.load(std::memory_order_acquire);}
    bool fresh_run()const{return running_progress()!=arm_progress_.load(std::memory_order_acquire);}
    // Same producer as push/arm. Physical isolation must precede this call.
    // A fresh request during drain restarts the full neutral ring witness.
    bool request_mute(bool isolated){
        auto s=state_.load(std::memory_order_acquire);
        if(!isolated||s>=0xfffffff8u){panic();return false;}
        if(phase(s)==fault)return false;
        auto next=((s&~mask)+8u)|draining;
        if(state_.compare_exchange_strong(s,next,std::memory_order_acq_rel))return true;
        // A concurrent drain->ready transition may be retried once; fail closed otherwise.
        if(phase(s)==ready && (s&~mask)==((next&~mask)-8u) &&
           state_.compare_exchange_strong(s,next,std::memory_order_acq_rel))return true;
        panic();return false;
    }
    unsigned progress()const{return progress_.load(std::memory_order_acquire);}
    unsigned queued()const{return head_.load(std::memory_order_acquire)-tail_.load(std::memory_order_acquire);}
    CYD_DMA_ISR_INLINE void panic(){state_.store(fault,std::memory_order_release);}
    CYD_DMA_ISR_INLINE bool begin_callback(){
        unsigned expected=0;
        if(callback_gate_.compare_exchange_strong(expected,callback_active,std::memory_order_acq_rel))return true;
        if(expected==callback_active)panic(); // unexpected overlapping callback
        return false;
    }
    CYD_DMA_ISR_INLINE void end_callback(){
        callback_gate_.fetch_and(~callback_active,std::memory_order_acq_rel);
    }
    // Worker only, after independent isolation. False means an admitted
    // callback may still use DMA; retain all resources and refuse cleanup.
    bool close_callbacks(){
        return !(callback_gate_.fetch_or(callback_closed,std::memory_order_acq_rel)&callback_active);
    }
    bool push(const std::int16_t* pcm){
        if(!pcm||(!primed()&&!is_running()))return false;
        auto h=head_.load(std::memory_order_relaxed);
        if(h-tail_.load(std::memory_order_acquire)>=depth)return false;
        auto& b=queue_[h%depth];
        for(unsigned i=0;i<frames;++i)b[i]=encode(pcm[i]);
        head_.store(h+1,std::memory_order_release);return true;
    }
    // Only the external supervisor may authorize after independent isolation,
    // stable neutral measurement, and fresh user action. No automatic retry.
    bool arm(bool physical_permit){
        return arm_generation(0,physical_permit);
    }
    // Explicit fresh intent, never reuse pre-cancellation authorization.
    bool arm_generation(unsigned token,bool physical_permit){
        if(token>0x1fffffffu||!physical_permit||queued()<2)return false;
        unsigned expected=(token<<3)|ready;
        if(state_.load(std::memory_order_acquire)!=expected)return false;
        arm_progress_.store(running_progress(),std::memory_order_release);
        return state_.compare_exchange_strong(expected,(token<<3)|running,std::memory_order_acq_rel);
    }
    // Called only from serialized DMA EOF callback. Writer must copy immediately
    // into exactly this completed buffer; no retaining pointers or retrying.
    template<class Write> CYD_DMA_ISR_INLINE void eof(void* address,std::size_t bytes,std::size_t converted,Write write){
        if(!address||bytes!=frames*2||converted!=bytes){panic();return;}
        unsigned slot=0;
        for(;slot<descriptors;++slot)if(addresses_[slot]==address||!addresses_[slot])break;
        if(slot==descriptors){panic();return;}
        // A repeated or skipped descriptor is not fresh DMA progress. Learn
        // the first ring by address, then require the same cyclic order.
        auto stamp=state_.load(std::memory_order_acquire);
        auto s=phase(stamp);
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
        if(s==draining){
            if(drain_token_!=stamp){drain_token_=stamp;drain_count_=0;}
            // Only the callback owns tail. Producer has stopped publishing.
            tail_.store(head_.load(std::memory_order_acquire),std::memory_order_release);
        }
        if(s==running){
            if(t==head_.load(std::memory_order_acquire)){panic();s=fault;}
            else b=&queue_[t%depth];
        }
        if(state_.load(std::memory_order_acquire)!=stamp)b=&neutral_;
        if(!write(address,bytes,b->data(),frames)){panic();return;}
        if(b!=&neutral_)tail_.store(t+1,std::memory_order_release);
        if(s==priming){
            if(neutral_visits_[slot]<2)++neutral_visits_[slot];
            bool all=true;for(auto n:neutral_visits_)all=all&&n==2;
            if(all){unsigned expected=priming;state_.compare_exchange_strong(expected,ready,std::memory_order_acq_rel);}
        }
        if(s==draining&&++drain_count_==2*descriptors){
            unsigned expected=stamp;
            state_.compare_exchange_strong(expected,(stamp&~mask)|ready,std::memory_order_acq_rel);
        }
        if(s==running&&state_.load(std::memory_order_acquire)==stamp)
            running_progress_.fetch_add(1,std::memory_order_release);
        if(!failed())progress_.fetch_add(1,std::memory_order_release);
    }
};
}

#undef CYD_DMA_ISR_INLINE
