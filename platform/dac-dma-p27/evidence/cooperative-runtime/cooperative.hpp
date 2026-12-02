#pragma once
#include <cstdint>
#include <limits>

namespace cyd_dma::experimental {
// Single producer/task only. No driver, ISR, gate, rearm or hardware activation.
// A transfer returns only once the strip buffer can be reused. All costs are
// caller-supplied conservative bounds, not bounds inferred from observations.
class Cooperative {
public:
    static constexpr unsigned depth=4, rows=8, height=240, period_us=5333;
    struct Budget { unsigned producer, touch, raster, transfer, guard; };
    struct Metric {
        std::uint64_t calls=0, overruns=0, maximum_us=0, timed_calls=0, total_us=0;
        std::uint64_t admission_checks=0, admission_denied=0, visual_denied=0;
        // Software queue budget margin only, not measured DMA deadline slack.
        std::int64_t minimum_admission_slack_us=std::numeric_limits<std::int64_t>::max();
    };
    struct Stats { Metric audio, touch, raster, transfer; std::uint64_t frames=0, deferred=0; unsigned min_queue=depth; };
    enum class Result { progress, pressure, inactive, fault, overrun, invalid };
    explicit Cooperative(Budget b): b_(b) {}
    const Stats& stats() const { return stats_; }
    unsigned next_row() const { return row_; }
    bool pending_strip() const { return pending_; }
    bool valid() const {
        return b_.producer && b_.touch && b_.raster && b_.transfer &&
            std::uint64_t(b_.producer)+b_.guard < period_us;
    }
    // Adapter: running(), failed(), queued(), now_us(), produce(), touch(),
    // raster(first,count), transfer(first,count). bool operation results.
    // Caller owns acquisition deadlines, lease polling and independent fault
    // isolation. A pressure/overrun/fault result is NOT a successful touch.
    // Non-running phases, fresh intent and rearm remain external responsibilities.
    template<class A> Result step(A& a,bool touch_due) {
        return step(a,touch_due,[](unsigned){return true;});
    }
    // Optional independent visual admission; audio refill/touch unchanged.
    template<class A,class VisualAdmission> Result step(A& a,bool touch_due,VisualAdmission visual) {
        return step_with_touch_due(a,[touch_due]{return touch_due;},visual);
    }
    // Sample acquisition readiness AFTER the producer refill, not before it.
    template<class A,class TouchDue,class VisualAdmission> Result step_with_touch_due(A& a,TouchDue touch_due,VisualAdmission visual) {
        if(!valid()) return Result::invalid;
        if(latched_!=Result::progress) return latched_;
        auto r=refill(a); if(r!=Result::progress) return r;
        if(touch_due()) {
            if(!admit(a,b_.touch,stats_.touch)) return deferred();
            r=invoke(a,stats_.touch,b_.touch,[&]{return a.touch();});
            if(r!=Result::progress) return r;
            r=refill(a); if(r!=Result::progress) return r;
        }
        if(!pending_) {
            if(!admit(a,b_.raster,stats_.raster)||!admit_visual(visual,b_.raster,stats_.raster)) return deferred();
            r=invoke(a,stats_.raster,b_.raster,[&]{return a.raster(row_,rows);});
            if(r!=Result::progress) return r;
            pending_=true;
        }
        r=refill(a); if(r!=Result::progress) return r;
        if(!admit(a,b_.transfer,stats_.transfer)||!admit_visual(visual,b_.transfer,stats_.transfer)) return deferred();
        r=invoke(a,stats_.transfer,b_.transfer,[&]{return a.transfer(row_,rows);});
        if(r!=Result::progress) return r;
        pending_=false; row_+=rows;
        if(row_==height){row_=0;++stats_.frames;}
        return Result::progress;
    }
private:
    Budget b_; Stats stats_{}; unsigned row_=0; bool pending_=false; Result latched_=Result::progress;
    Result deferred(){++stats_.deferred;return Result::pressure;}
    template<class A> Result state(A& a) {
        if(a.failed())return latched_=Result::fault;
        if(!a.running()){pending_=false;row_=0;return Result::inactive;}
        return Result::progress;
    }
    template<class A> unsigned queue(A& a) {
        const unsigned q=a.queued();if(q<stats_.min_queue)stats_.min_queue=q;return q;
    }
    bool reserve(unsigned q,unsigned cost,Metric& m) {
        ++m.admission_checks;
        if(q>depth){++m.admission_denied;return false;}
        const auto slack=std::int64_t(q)*period_us-std::int64_t(cost)-b_.producer-b_.guard;
        if(slack<m.minimum_admission_slack_us)m.minimum_admission_slack_us=slack;
        if(slack<=0){++m.admission_denied;return false;}
        return true;
    }
    template<class A> bool admit(A& a,unsigned cost,Metric& m) {
        return reserve(queue(a),cost,m);
    }
    template<class V> bool admit_visual(V& visual,unsigned cost,Metric& m) {
        if(visual(cost))return true;
        ++m.visual_denied;return false;
    }
    template<class A,class F> Result invoke(A& a,Metric& m,unsigned bound,F f) {
        auto s=state(a);if(s!=Result::progress)return s;
        const std::uint64_t begin=a.now_us();const bool ok=f();const std::uint64_t end=a.now_us();
        ++m.calls;
        if(end>=begin){
            const auto elapsed=end-begin;
            ++m.timed_calls;
            if(elapsed>m.maximum_us)m.maximum_us=elapsed;
            const auto limit=std::numeric_limits<std::uint64_t>::max();
            m.total_us=elapsed>limit-m.total_us?limit:m.total_us+elapsed;
        }
        if(end<begin || end-begin>bound){++m.overruns;return latched_=Result::overrun;}
        if(!ok)return latched_=Result::fault;
        return state(a);
    }
    template<class A> Result refill(A& a) {
        for(unsigned i=0;i<=depth;++i){
            auto s=state(a);if(s!=Result::progress)return s;
            const auto q=queue(a);
            if(q>depth)return latched_=Result::fault;
            if(q==depth)return Result::progress;
            if(!reserve(q,0,stats_.audio))return deferred();
            s=invoke(a,stats_.audio,b_.producer,[&]{return a.produce();});
            if(s!=Result::progress)return s;
        }
        return queue(a)==depth?Result::progress:deferred();
    }
};
} // namespace cyd_dma::experimental
