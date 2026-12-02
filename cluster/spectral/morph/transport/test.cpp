#include "endpoint.hpp"
#include <cassert>
#include <cstdio>
using namespace morph;
using namespace morph::transport;
static Request gesture(uint32_t seq,uint32_t epoch=123) {
    Request q{}; head(q.data(),1,epoch,seq,20);
    for(unsigned i=0;i<4;++i) {
        q[16+i]=uint8_t(seq*(i+3)); q[20+4*i]=uint8_t(4+i*3+seq/40);
        q[21+4*i]=uint8_t(1+i); q[22+4*i]=uint8_t((seq%40)*64/39); q[23+4*i]=uint8_t(240-i*30);
    }
    return q;
}
int main() {
    Controller c(123); Worker w(123); unsigned rem=0,local=0,busy=0,rejected=0; uint64_t digest=0;
    for(uint32_t seq=1;seq<=120;++seq) {
        const auto q=gesture(seq); const uint32_t start=0xffff0000u+seq*30000u;
        Job oracle; assert(oracle.start(q)); for(unsigned i=0;i<24;++i) oracle.step();
        const bool lost=seq%7==0, refused=seq%11==0, disabled=seq%13==0;
        assert(c.begin(q,start,!disabled,[&](const Request& r){
            if(refused) return false;
            if(!lost) {
                assert(w.receive(r.data(),r.size(),start)==Admission::started);
                assert(w.receive(r.data(),r.size(),start)==Admission::duplicate);
                auto corrupt=r; corrupt[16]^=1;
                assert(w.receive(corrupt.data(),corrupt.size(),start)==Admission::rejected); ++rejected;
                auto next=gesture(seq+1); assert(w.receive(next.data(),next.size(),start)==Admission::busy); ++busy;
            }
            return true;
        }));
        if(refused||disabled) assert(c.scheduler.state==State::local);
        if(seq%17==0) c.lost();
        bool ready=false; Reply out{};
        for(unsigned t=0;t<25000;t+=100) {
            const auto now=start+t;
            w.step(now,[&](const Reply& r){
                if(seq%5==0&&t<2600) return false; // bounded TX backpressure
                const bool admitted=c.receive(r.data(),r.size(),now);
                if(!admitted) ++rejected;
                assert(!c.receive(r.data(),r.size(),now)); ++rejected;
                return true;
            });
            c.step(now);
            if(c.take(out,now)) { ready=true;break; }
        }
        assert(ready&&out==oracle.result);
        if(c.scheduler.remote) ++rem; else ++local;
        for(unsigned k=0;k<B;++k) digest+=u16(out.data()+H+2*k);
        w.expire(start+Scheduler::lease);
    }
    // Exact retry gets cached result before lease, conflicting/expired replay cannot execute.
    Worker retry(123); auto q=gesture(1); assert(retry.receive(q.data(),q.size(),0)==Admission::started);
    unsigned sent=0; Reply first{};
    for(unsigned i=0;i<24;++i) retry.step(i*100,[&](const Reply& r){first=r;++sent;return true;});
    assert(sent==1&&retry.receive(q.data(),q.size(),2400)==Admission::cached);
    retry.step(2400,[&](const Reply& r){assert(r==first);++sent;return true;});
    assert(sent==2&&retry.receive(q.data(),q.size(),5000)==Admission::rejected);
    auto other=gesture(2,124); assert(retry.receive(other.data(),other.size(),5001)==Admission::rejected);
    assert(retry.receive(q.data(),q.size()-1,5001)==Admission::rejected);
    assert(!c.receive(nullptr,Reply{}.size(),0));
    assert(digest==2097555&&rem+local==120&&rem&&local);
    std::printf("PASS frames=120 digest=%llu remote=%u local=%u busy=%u rejected=%u controller=%zu worker=%zu\n",static_cast<unsigned long long>(digest),rem,local,busy,rejected,sizeof(c),sizeof(w));
}
