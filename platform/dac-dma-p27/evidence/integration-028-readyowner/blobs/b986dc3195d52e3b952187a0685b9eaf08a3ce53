#pragma once
#include "idf_bridge.hpp"
namespace cyd_dma {
// Research-only disposition control. NOT physical isolation, SDK cancellation,
// bounded driver shutdown, or permission to destroy the worker/bridge/session.
// One supervisor owns request/poll, one SDK worker owns start/run. Keep every
// object alive until a separately authorized reset, even after a timeout.
// Clock is shared monotonic uint32 milliseconds; observe within half a wrap.
class ShutdownSupervisor {
public:
    enum class State : unsigned { idle, pending, running, disabled_retained, quarantined };
private:
    Session& session_;
    const std::uint32_t budget_;
    std::uint32_t start_=0; // published by request; immutable afterwards
    std::atomic<unsigned> state_{unsigned(State::idle)};
    bool expired(std::uint32_t now) const { return std::uint32_t(now-start_)>=budget_; }
    bool transition(State from,State to){
        unsigned expected=unsigned(from);
        return state_.compare_exchange_strong(expected,unsigned(to),std::memory_order_acq_rel);
    }
public:
    ShutdownSupervisor(Session& s,std::uint32_t budget):session_(s),budget_(budget){}
    State state() const { return State(state_.load(std::memory_order_acquire)); }
    bool request(std::uint32_t now){
        session_.panic(); // electrical gate must operate separately
        if(state()!=State::idle)return false;
        start_=now;
        if(!budget_||budget_>0x7fffffffu){
            state_.store(unsigned(State::quarantined),std::memory_order_release);return false;
        }
        state_.store(unsigned(State::pending),std::memory_order_release);return true;
    }
    State poll(std::uint32_t now){
        auto s=state();
        if((s==State::pending||s==State::running)&&expired(now)){
            // If worker claimed pending concurrently, retry once for running.
            if(!transition(s,State::quarantined)&&s==State::pending)
                (void)transition(State::running,State::quarantined);
        }
        return state();
    }
    template<class Clock> bool run(IdfBridge& bridge,IsolationCheck isolated,Clock now){
        if(!transition(State::pending,State::running))return false;
        if(expired(now())||state()!=State::running){
            (void)transition(State::running,State::quarantined);return false;
        }
        // SDK worker only. This call CAN stall indefinitely. No guarantee of
        // an atomic boundary with poll; physical gate remains independent.
        const bool ok=bridge.stop(isolated);
        const bool timely=!expired(now());
        if(!ok||!timely){(void)transition(State::running,State::quarantined);return false;}
        return transition(State::running,State::disabled_retained);
    }
};
}
