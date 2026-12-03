#include "radio_surface_binding.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace morph;
using Bnd=cyd::platform::RadioSurfaceBinding;
struct Frame {uint16_t size;uint8_t bytes[Reply{}.size()];};
struct Queue {
    std::array<Frame,4> slots{}; unsigned head=0,n=0,drops=0,pops=0;
    bool push(const uint8_t* p,std::size_t len){if(n==slots.size()){++drops;return false;}auto& f=slots[(head+n)%slots.size()];f={};f.size=uint16_t(len);if(len<=sizeof(f.bytes))std::memcpy(f.bytes,p,len);++n;return true;}
    bool pop(Frame& f){++pops;if(!n)return false;f=slots[head];head=(head+1)%slots.size();--n;return true;}
};
static void replay(uint32_t base){
    Bnd app(71),local(71);radio::Node node(71);Queue queue,empty;
    unsigned sends=0,requests=0;bool paired=true,refuse=false,drop=false;uint32_t now=base;
    auto clock=[&]{return now;};
    auto send=[&](const auto& p){++sends;if(p.size()==Request{}.size()){++requests;if(refuse)return false;}if(!drop)(void)node.receive(p.data(),p.size(),now);return true;};
    auto admit=[](Bnd::Work){return true;};
    auto tick=[&]{app.service<Frame>(paired,clock,[&](Frame& f){return queue.pop(f);},send,admit);local.service<Frame>(false,clock,[&](Frame& f){return empty.pop(f);},[](const auto&){assert(false);return false;},admit);node.step(now,[&](const auto& p){return queue.push(p.data(),p.size());});};
    // Unprovisioned request remains local, no traffic.
    app.enable(true,false);tick();assert(!app.enabled()&&sends==0);
    app.enable(true,true);tick();now+=100;tick();assert(app.ready(now));
    // A full queue cannot cause unbounded owner work; malformed lengths rejected.
    uint8_t dummy[1]={0};for(unsigned i=0;i<4;++i)assert(queue.push(dummy,999));assert(!queue.push(dummy,999));
    unsigned before=queue.pops;
    app.service<Frame>(paired,clock,[&](Frame& f){return queue.pop(f);},send,[](Bnd::Work){return false;});
    assert(queue.pops==before&&queue.n==4&&app.counters().service_deferred==1);
    unsigned quota=2;app.service<Frame>(paired,clock,[&](Frame& f){return queue.pop(f);},send,[&](Bnd::Work w){if(w==Bnd::Work::service)return true;if(!quota)return false;--quota;return true;});
    assert(queue.n==2&&queue.pops-before==2&&app.counters().rejected==2);
    tick();assert(queue.n==0&&app.counters().rejected==4);
    // Real matched consumer and node; both advance on the same logical clock.
    for(unsigned t=10000;t<50000;t+=100){now=base+t;if(t%1000==0){app.contact(true,80,90,now);local.contact(true,80,90,now);}tick();}
    assert(app.remote_count()==1&&local.local_count()==1);
    before=sends;bool heard=false;std::array<int16_t,128> a{},b{};
    for(unsigned i=0;i<100;++i){app.pcm(a.data());local.pcm(b.data());assert(a==b);heard|=std::any_of(a.begin(),a.end(),[](auto v){return v!=0;});}assert(heard&&sends==before);
    std::array<uint16_t,Bnd::Surface::width*Bnd::Surface::strip> ra{},rb{};
    for(unsigned y=0;y<Bnd::Surface::height;y+=Bnd::Surface::strip){assert(Bnd::Surface::raster(app.snapshot(),y,Bnd::Surface::strip,ra.data()));assert(Bnd::Surface::raster(local.snapshot(),y,Bnd::Surface::strip,rb.data()));assert(ra==rb);}
    // Backpressure -> immediate fallback; no artificial retries.
    now=base+50000;refuse=true;app.contact(true,120,90,now);tick();assert(app.state()==State::local&&app.counters().send_refused==1);
    for(unsigned t=50100;t<55000;t+=100){now=base+t;tick();}assert(app.local_count()==1);
    // Disable in flight, including a queued reply, before any further radio work.
    refuse=false;now=base+55000;app.contact(true,160,90,now);tick();assert(app.state()==State::waiting);
    paired=false;before=sends;assert(queue.push(dummy,999));tick();assert(!app.enabled()&&app.state()==State::local&&sends==before&&app.counters().discarded>=1);
    paired=true;for(unsigned t=55100;t<59000;t+=100){now=base+t;tick();}assert(!app.enabled()&&app.local_count()==2&&sends==before);
    app.cancel();for(unsigned i=0;i<30;++i)app.pcm(a.data());assert(std::all_of(a.begin(),a.end(),[](auto v){return v==0;}));
    std::printf("base=%u remote=%u local=%u requests=%u refused=%u rejected=%u discarded=%u queue_drop=%u exact_pcm=12800 exact_rgb565=76800\n",base,app.remote_count(),app.local_count(),requests,app.counters().send_refused,app.counters().rejected,app.counters().discarded,queue.drops);
}
static void delayed_reply(){
    Bnd app(71);radio::Node node(71);Queue q;uint32_t now=0xfffffff0u;
    auto send=[&](const auto& p){return node.receive(p.data(),p.size(),now);};
    auto pop=[&](Frame& f){return q.pop(f);};
    auto clock=[&]{return now;};
    auto admit=[](Bnd::Work){return true;};
    auto tick=[&]{app.service<Frame>(true,clock,pop,send,admit);node.step(now,[&](const auto& p){return q.push(p.data(),p.size());});};
    app.enable(true,true);tick();++now;tick();assert(app.ready(now));
    ++now;const auto start=now;app.contact(true,80,90,now);tick();assert(app.state()==State::waiting);
    for(unsigned i=1;i<24;++i){now=start+i;node.step(now,[&](const auto& p){return q.push(p.data(),p.size());});}
    assert(q.n==1);now=start+Scheduler::lease;
    const auto rejected=app.counters().rejected;tick();assert(app.counters().rejected==rejected+1&&app.state()==State::local);
    for(unsigned i=1;i<=24;++i){now=start+Scheduler::lease+100*i;tick();}
    assert(app.local_count()==1&&app.remote_count()==0);
    std::puts("queued reply at 5000us rejected using owner clock; local publication PASS");
}
int main(){delayed_reply();replay(1000);replay(0xffff8000u);std::printf("binding=%zu surface=%zu\n",sizeof(Bnd),sizeof(morph::performance::cyd::RadioSurface));}
