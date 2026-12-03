#pragma once
// Original spectral transport consumer. Single control-task owner; caller authenticates peer.
#include "../morph.hpp"
#include <algorithm>
namespace morph::transport {
struct Controller {
    explicit Controller(uint32_t epoch): scheduler(epoch) {}
    Scheduler scheduler;
    // Caller may opt in only after provisioning. A rejected enqueue starts local work immediately.
    template<class Send> bool begin(const Request& q,uint32_t now,bool remote,Send&& send) {
        if(!scheduler.begin(q,now,remote)) return false;
        if(remote&&!send(q)) lost();
        return true;
    }
    void lost() { if(scheduler.state==State::waiting) scheduler.state=State::local; }
    bool receive(const uint8_t* bytes,std::size_t n,uint32_t now) {
        if(!bytes||n!=Reply{}.size()) return false;
        Reply r{}; std::copy_n(bytes,n,r.begin()); return scheduler.accept(r,now);
    }
    State step(uint32_t now) { return scheduler.step(now); }
    bool take(Reply& r,uint32_t now) { return scheduler.take(r,now); }
};
enum class Admission { rejected, started, duplicate, cached, busy };
struct Worker {
    explicit Worker(uint32_t e):epoch(e) {}
    const uint32_t epoch;
    Job job{};
    uint32_t last=0, began=0;
    bool active=false, cached=false, pending=false;
    // No new job can replace unfinished work; exact duplicate only, never a conflicting payload.
    Admission receive(const uint8_t* bytes,std::size_t n,uint32_t now) {
        if(!bytes||n!=Request{}.size()) return Admission::rejected;
        Request q{}; std::copy_n(bytes,n,q.begin());
        if(!valid(q)||u32(q.data()+4)!=epoch) return Admission::rejected;
        expire(now);
        const uint32_t seq=u32(q.data()+8);
        if(seq<last) return Admission::rejected;
        if(seq==last) {
            if(q!=job.q) return Admission::rejected;
            if(active) return Admission::duplicate;
            if(cached) { pending=true; return Admission::cached; }
            return Admission::rejected;
        }
        if(active||pending) return Admission::busy;
        if(!job.start(q)) return Admission::rejected;
        last=seq; began=now; active=true; cached=false; return Admission::started;
    }
    void expire(uint32_t now) {
        if(uint32_t(now-began)>=Scheduler::lease) { active=false; cached=false; pending=false; }
    }
    // At most one compute slice and one nonblocking enqueue per invocation.
    template<class Send> void step(uint32_t now,Send&& send) {
        expire(now);
        if(active&&job.step()) { active=false; cached=true; pending=true; }
        if(pending&&send(job.result)) pending=false;
    }
};
} // namespace morph::transport
