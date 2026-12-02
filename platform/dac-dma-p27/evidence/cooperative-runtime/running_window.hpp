#pragma once
#include "cooperative.hpp"
#include <limits>

namespace cyd_dma::experimental {
// Single control/producer owner; no hardware activation or permission grant.
// Adapter's lease poll observes independently supplied armed state; renewal is
// only a request for the existing independent watchdog, never electrical proof.
class RunningWindow {
public:
    using Time=std::uint64_t;
    enum class Result { progress, pressure, inactive, cancelled, fault };
    struct Outcome { Result result; bool renew; };
    RunningWindow(Cooperative::Budget budget, unsigned touch_period_us, unsigned touch_gap_us)
        : budget_(budget), coop_(budget), period_(touch_period_us), gap_(touch_gap_us) {}
    const Cooperative::Stats& stats() const { return coop_.stats(); } // current generation
    const Cooperative::Stats& previous_stats() const { return previous_; }
    unsigned next_row() const { return coop_.next_row(); }
    bool pending_strip() const { return coop_.pending_strip(); }
    // armed_since is captured by the owner at successful arm, not first step.
    // Adapter: Cooperative operations, generation(), cancel(), poll_lease(bool),
    // touch(absolute_deadline_us) instead of touch(). A failed acquisition must
    // never dispatch a release; valid acquisition must precede its deadline.
    template<class A> Outcome step(A& a, Time armed_since) {
        if(terminal_)return {Result::fault,false};
        const auto now=clock(a);
        if(bad_clock_||!valid()||a.failed())return fail(a);
        if(!a.running()) { clear_epoch();return poll(a,Result::inactive,false); }
        const unsigned generation=a.generation();
        if(!active_||generation!=generation_) {
            clear_epoch();active_=true;generation_=generation;armed_since_=armed_since;
            last_touch_=armed_since;
        }
        if(armed_since!=armed_since_||now<last_touch_||!deadline_valid())return fail(a);
        if(expired(now))return cancel(a);
        Proxy<A> proxy{*this,a};
        auto r=coop_.step_with_touch_due(proxy,[&]{
            const auto t=clock(a);
            return !bad_clock_&&!expired(t)&&(!has_touch_||t-last_touch_>=period_);
        },[&](unsigned cost){
            // Reserve time for the next acquisition as well as the visual operation.
            // Strict inequality matches the absolute acquisition expiry rule.
            const auto t=clock(a);
            return !bad_clock_&&!expired(t)&&
                Time(cost)+budget_.touch+budget_.guard < Time(gap_)-(t-last_touch_);
        });
        const auto after=clock(a);
        if(bad_clock_||a.failed()||r==Cooperative::Result::overrun||r==Cooperative::Result::invalid)
            return fail(a);
        if(proxy.bad_acquisition)return cancel(a);
        if(r==Cooperative::Result::fault)return fail(a);
        if(!a.running()||a.generation()!=generation_) {
            clear_epoch();return poll(a,Result::inactive,false);
        }
        if(expired(after))return cancel(a);
        return poll(a,r==Cooperative::Result::pressure?Result::pressure:Result::progress,has_touch_);
    }
private:
    Cooperative::Budget budget_; Cooperative coop_; unsigned period_,gap_;
    Cooperative::Stats previous_{};
    Time armed_since_=0,last_touch_=0,last_clock_=0;
    unsigned generation_=0;
    bool active_=false,has_touch_=false,clock_seen_=false,bad_clock_=false,terminal_=false;
    bool valid()const{return coop_.valid()&&period_&&period_<gap_;}
    bool deadline_valid()const{return last_touch_<=std::numeric_limits<Time>::max()-gap_;}
    bool expired(Time now)const{return !deadline_valid()||now<last_touch_||now-last_touch_>=gap_;}
    template<class A> Time clock(A& a) {
        const Time t=a.now_us();
        if(clock_seen_&&t<last_clock_)bad_clock_=true;
        clock_seen_=true;last_clock_=t;return t;
    }
    void clear_epoch(){if(active_){previous_=coop_.stats();coop_=Cooperative(budget_);}active_=has_touch_=false;}
    template<class A> Outcome fail(A& a,bool cancel_already=false) {
        terminal_=true;
        if(!cancel_already)(void)a.cancel();
        (void)a.poll_lease(false);
        return {Result::fault,false};
    }
    template<class A> Outcome cancel(A& a) {
        const bool accepted=a.cancel();
        clear_epoch();
        if(!accepted||a.running()||a.failed())return fail(a,true);
        return poll(a,Result::cancelled,false);
    }
    template<class A> Outcome poll(A& a,Result r,bool eligible) {
        const bool already_cancelled=r==Result::cancelled;
        const auto before=clock(a);
        if(bad_clock_)return fail(a,already_cancelled);
        if(active_&&a.running()&&expired(before))return cancel(a);
        const bool renewal=a.poll_lease(true);
        const auto after=clock(a);
        if(bad_clock_||a.failed())return fail(a,already_cancelled);
        if(active_&&a.running()&&expired(after))return cancel(a);
        if(active_&&(!a.running()||a.generation()!=generation_)){
            clear_epoch();return {Result::inactive,false};
        }
        return {r,eligible&&renewal&&a.running()};
    }
    template<class A> struct Proxy {
        RunningWindow& w; A& a; bool bad_acquisition=false;
        bool running(){return a.running()&&a.generation()==w.generation_&&!w.expired(w.clock(a))&&!w.bad_clock_;}
        bool failed(){return a.failed();}
        unsigned queued(){return a.queued();}
        Time now_us(){return w.clock(a);}
        bool produce(){return a.produce();}
        bool raster(unsigned y,unsigned n){return a.raster(y,n);}
        bool transfer(unsigned y,unsigned n){return a.transfer(y,n);}
        bool touch(){
            const auto start=w.clock(a);
            if(w.bad_clock_||w.expired(start)){bad_acquisition=true;return false;}
            const bool ok=a.touch(w.last_touch_+w.gap_);
            const auto end=w.clock(a);
            if(!ok||w.bad_clock_||w.expired(end)){bad_acquisition=true;return false;}
            w.last_touch_=start;w.has_touch_=true;
            return true;
        }
    };
};
} // namespace cyd_dma::experimental
