#include "dma_session.hpp"
#include "lease_monitor.hpp"
#include <cassert>
#include <iostream>
using cyd_dma::Session;
struct Model {
    Session s;
    cyd_dma::LeaseMonitor lease{s,0};
    std::array<std::array<std::uint8_t,256>,4> ring{};
    std::array<std::int16_t,128> pcm{};
    unsigned seq=0, now=0;
    void eof(bool cancel_in_write=false){
        auto& d=ring[seq++%4];
        s.eof(d.data(),256,256,[&](void* a,std::size_t bytes,const std::uint8_t* p,std::size_t n){
            assert(a==d.data()&&bytes==256&&n==128);
            if(cancel_in_write)assert(s.request_mute(true));
            for(unsigned i=0;i<n;++i)d[2*i+1]=p[i];
            return true;
        });now+=5;
    }
    void fill(std::int16_t code,unsigned n){pcm.fill(code);for(unsigned i=0;i<n;++i)assert(s.push(pcm.data()));}
    bool poll(bool armed){return lease.poll(now,armed,true);}
    bool neutral()const{for(auto& d:ring)for(unsigned i=0;i<128;++i)if(d[2*i+1]!=128)return false;return true;}
    void prime(){for(unsigned i=0;i<8;++i){eof();assert(!poll(false));}assert(s.primed());}
};
int main(){
    unsigned cases=0;
    for(unsigned offset=0;offset<4;++offset)for(unsigned depth=2;depth<=4;++depth){
        Model m;m.prime();m.fill(12000,depth);assert(m.s.arm(true));
        for(unsigned i=0;i<offset;++i){m.eof();assert(m.poll(true));m.fill(12000,1);}
        auto old=m.s.generation();assert(m.s.request_mute(true));assert(!m.s.is_running()&&!m.s.failed());
        assert(!m.poll(false));assert(!m.s.push(m.pcm.data()));assert(!m.s.arm_generation(old,true));
        for(unsigned i=0;i<8;++i){m.eof();assert(!m.poll(false));assert(m.s.primed()==(i==7));}
        assert(m.neutral()&&m.s.queued()==0);m.fill(-12000,2);
        assert(!m.s.arm(true)&&!m.s.arm_generation(old,true));assert(m.s.arm_generation(m.s.generation(),true));
        assert(!m.poll(true));m.eof();assert(m.poll(true));
        const auto& d=m.ring[(m.seq-1)%4];for(unsigned i=0;i<128;++i)assert(d[2*i+1]==Session::encode(-12000));
        m.s.panic();assert(!m.s.request_mute(true)&&!m.s.arm_generation(m.s.generation(),true));++cases;
    }
    // Cancellation during an already executing write cannot retract that write;
    // the newer token must still obtain eight complete subsequent neutral EOFs.
    Model r;r.prime();r.fill(12000,2);assert(r.s.arm(true));r.eof(true);assert(!r.poll(false));
    for(unsigned i=0;i<4;++i){r.eof();assert(!r.poll(false));}
    auto old=r.s.generation();assert(r.s.request_mute(true));
    for(unsigned i=0;i<8;++i){r.eof();assert(!r.poll(false));assert(r.s.primed()==(i==7));}
    assert(r.neutral()&&r.s.queued()==0&&r.s.generation()!=old);
    Model early;assert(early.s.request_mute(true));for(unsigned i=0;i<8;++i){early.eof();assert(!early.poll(false));}assert(early.s.primed());
    Model stalled;assert(stalled.s.request_mute(true));assert(!stalled.lease.poll(250,false,true)&&stalled.s.failed());
    Model denied;denied.prime();assert(!denied.s.request_mute(false)&&denied.s.failed());
    Model late;late.prime();assert(late.s.request_mute(true));late.eof();assert(!late.lease.poll(late.now+20,false,true)&&late.s.failed());
    std::cout<<"PASS "<<cases<<" queue/ring combinations: stale token rejected, 96 neutral EOFs, empty queue, fresh PCM and lease only after running EOF; cancellation during write, repeat drain, startup cancellation, denied isolation and stalled drain\n";
}
