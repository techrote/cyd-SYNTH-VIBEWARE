// Independent HYBRID088 endpoint boundary witness; modeled clock, no radio.
#include "endpoint.hpp"
#include <cassert>
#include <cstdio>
using namespace morph;
using namespace morph::transport;
static Request request(uint32_t seq,uint32_t epoch=73) {
    Request q{}; head(q.data(),1,epoch,seq,20);
    for(unsigned i=0;i<4;++i) {
        q[16+i]=uint8_t(seq+i*91); q[20+4*i]=uint8_t(1+(seq+i*13)%63);
        q[21+4*i]=uint8_t(1+(seq+i)%32); q[22+4*i]=uint8_t((seq+i*17)%65);
        q[23+4*i]=uint8_t(255-i*57);
    }
    return q;
}
static Reply reference(const Request& q) {
    Job j; assert(j.start(q)); for(unsigned i=0;i<24;++i) j.step(); return j.result;
}
int main() {
    unsigned cases=0;
    for(uint32_t start: {0u,0xfffffff0u,0x7fffffffu,0xffffed00u}) {
        auto a=request(1), b=request(2), bad=request(1,74);
        auto expected=reference(a); Worker w(73); Controller c(73);
        assert(c.begin(a,start,true,[&](const Request& q){return w.receive(q.data(),q.size(),start)==Admission::started;}));
        // A completed result whose TX is refused cannot be displaced, even by higher sequence.
        unsigned sends=0;
        for(unsigned i=0;i<24;++i) w.step(start+i*100,[&](const Reply& r){assert(r==expected);++sends;return false;});
        assert(sends==1&&w.pending&&!w.active&&w.cached);
        assert(w.receive(b.data(),b.size(),start+2400)==Admission::busy);
        assert(w.receive(bad.data(),bad.size(),start+2400)==Admission::rejected);
        auto conflicting=a; conflicting[16]^=1;
        assert(w.receive(conflicting.data(),conflicting.size(),start+2400)==Admission::rejected);
        assert(w.receive(a.data(),a.size(),start+4999)==Admission::cached);
        w.step(start+4999,[&](const Reply& r){assert(r==expected);assert(c.receive(r.data(),r.size(),start+4999));++sends;return true;});
        Reply out{}; assert(c.take(out,start+24999)&&out==expected);
        assert(!c.take(out,start+24999));
        w.step(start+5000,[&](const Reply&){assert(false);return true;});
        assert(w.receive(a.data(),a.size(),start+5000)==Admission::rejected);
        assert(w.receive(b.data(),b.size(),start+5000)==Admission::started);
        assert(w.receive(a.data(),a.size(),start+5001)==Admission::rejected); ++cases;
        // Explicit loss is immediate, not delayed until lease. Reject late valid reply.
        Controller l(73); assert(l.begin(a,start,true,[](const Request&){return true;}));
        l.lost(); l.lost(); assert(l.scheduler.state==State::local);
        assert(!l.receive(expected.data(),expected.size(),start+1));
        for(unsigned i=0;i<24;++i) l.step(start+1+i);
        assert(l.take(out,start+24)&&out==expected&&!l.scheduler.remote); ++cases;
        // Exact worker expiry with refused send; no extra send at boundary.
        Worker e(73); assert(e.receive(a.data(),a.size(),start)==Admission::started);
        for(unsigned i=0;i<24;++i) e.step(start+i,[&](const Reply&){return false;});
        e.step(start+5000,[&](const Reply&){assert(false);return true;});
        assert(!e.pending&&!e.cached&&!e.active);
        assert(e.receive(b.data(),b.size(),start+5000)==Admission::started); ++cases;
        // Controller rejects exactly-on-lease reply and resumes local, then expires publication.
        Controller d(73); assert(d.begin(a,start,true,[](const Request&){return true;}));
        assert(!d.receive(expected.data(),expected.size(),start+5000));
        for(unsigned i=0;i<24;++i) d.step(start+5000+i);
        assert(!d.take(out,start+25000));
        assert(d.begin(b,start+25001,true,[](const Request&){return false;}));
        assert(d.scheduler.state==State::local);
        assert(d.step(start+50001)==State::expired); assert(d.scheduler.clear_expired());
        assert(!d.begin(b,start+50002,false,[](const Request&){assert(false);return false;})); ++cases;
    }
    std::printf("PASS endpoint-boundary cases=%u\n",cases);
}
