// CYD-CLUSTER-001: deterministic queue and atomic presentation witness.
// Actual portable core; one pending TX per peer and eight RX entries are a
// synchronous model of firmware/multi_main.cpp, not FreeRTOS or physical radio.
#include "multi_field.hpp"
#include <cstdlib>
#include <iostream>
using namespace cluster;
using namespace cluster::av;
static unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)) { std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<'\n'; std::exit(1); } } while(false)
struct Bus {
    struct Packet { unsigned slot; Frame frame; };
    std::array<Worker,2> workers{{Worker(91),Worker(92)}};
    std::array<Frame,2> tx{}, last{};
    std::array<Packet,8> rx{};
    unsigned head=0,count=0,drops=0,peak=0;
    std::array<unsigned,2> busy{},sent{};
    bool enqueue(unsigned slot,const Frame& frame) {
        CHECK(slot<2&&frame.size!=0);
        if(tx[slot].size) { ++busy[slot]; return false; }
        tx[slot]=frame; ++sent[slot]; return true;
    }
    bool arrival(unsigned slot,const Frame& frame) {
        CHECK(slot<2&&frame.size!=0);
        if(count==rx.size()) { ++drops; return false; }
        rx[(head+count)%rx.size()]={slot,frame}; ++count;
        if(count>peak) peak=count;
        return true;
    }
    void service(unsigned slot) {
        if(!tx[slot].size) return;
        const auto f=tx[slot]; tx[slot]={};
        const auto answer=workers[slot].receive(f);
        CHECK(answer.size!=0); last[slot]=answer; arrival(slot,answer);
    }
    void drain(MultiField& field,uint32_t now) {
        while(count) {
            const auto p=rx[head]; head=(head+1)%rx.size(); --count;
            field.receive(p.slot,p.frame,now);
        }
    }
};
static void snapshot(const MultiField& field,const Job& expected,const Grid& grid,bool gate) {
    CHECK(field.grid()==grid);
    CHECK(field.shown().seed==expected.seed&&field.shown().particles==expected.particles);
    CHECK(field.shown().steps==expected.steps&&field.shown().x==expected.x&&field.shown().y==expected.y);
    CHECK(field.sound()==controls(grid,gate));
    std::array<uint16_t,width> a{},b{};
    for(unsigned y: {0u,119u,239u}) {
        row(field.grid(),field.shown(),y,a.data()); row(grid,expected,y,b.data()); CHECK(a==b);
    }
    Voice va,vb; std::array<int16_t,128> pcm{},reference{};
    va.render(field.sound(),pcm.data(),pcm.size()); vb.render(controls(grid,gate),reference.data(),reference.size());
    CHECK(pcm==reference);
}
// outcome 0: saturation then accepted retry; 1: exact deadline RX; 2: late RX.
static void exercise(unsigned slow,unsigned outcome,uint32_t base) {
    const unsigned fast=1-slow;
    MultiField field; field.configure(2,91,92); field.gate(true);
    Bus bus;
    auto send=[&](unsigned slot,const Frame& f){return bus.enqueue(slot,f);};
    auto tick=[&](unsigned offset,bool start=false){field.tick(base+offset,send,start);};
    auto drain=[&](unsigned offset){bus.drain(field,base+offset);};
    tick(0); bus.service(0); bus.service(1); drain(0);
    CHECK(field.ready(0)&&field.ready(1));
    field.xy(1000,2000); tick(1,true); bus.service(0); bus.service(1); drain(2);
    CHECK(!field.pending()&&field.stats().batches==1&&field.remote_cohorts()==2);
    const Job old=field.shown(); const Grid old_grid=local_cohorts(cohorts(1,1000,2000));
    snapshot(field,old,old_grid,true);
    const auto stale=bus.last;
    field.xy(58000,45000); tick(251,true);
    CHECK(field.pending()&&field.stats().batches==1);
    bus.service(fast); drain(252);
    CHECK(field.pending()&&field.stats().remote==3&&field.stats().batches==1);
    snapshot(field,old,old_grid,true);
    // Changing touch and gate must not publish a partial cohort or overwrite
    // the active job coordinates. A deliberate mute is independent of RX.
    field.xy(12345,34567); field.gate(false); snapshot(field,old,old_grid,false);
    field.gate(true);
    for(unsigned i=253;i<=272;++i) { tick(i); CHECK(field.pending()); }
    CHECK(bus.busy[slow]==2&&bus.busy[fast]==0);
    CHECK(field.link_stats(slow).busy==2&&field.link_stats(slow).retries==2);
    // Old, authenticated responses consume all eight modeled RX slots. The
    // actual Worker response is dropped, not delivered through a side channel.
    for(unsigned i=0;i<8;++i) CHECK(bus.arrival(i%2,stale[i%2]));
    bus.service(slow); CHECK(bus.drops==1&&bus.peak==8); drain(273);
    CHECK(field.pending()&&field.stats().batches==1&&field.stats().remote==3);
    snapshot(field,old,old_grid,true);
    for(unsigned i=274;i<=281;++i) tick(i);
    CHECK(bus.tx[slow].size&&field.pending());
    if(outcome==0) { bus.service(slow); drain(282); }
    else {
        // Retain pending TX across additional retries. Deliver exactly at
        // expiration (before poll), or after expiration (after poll).
        for(unsigned i=282;i<311;++i) { tick(i); CHECK(field.pending()); }
        if(outcome==1) { bus.service(slow); drain(311); tick(311); }
        else { tick(311); bus.service(slow); drain(312); }
    }
    const Job completed{2,1024,64,58000,45000};
    const Grid completed_grid=local_cohorts(cohorts(2,58000,45000));
    CHECK(completed_grid!=old_grid);
    CHECK(!field.pending()&&field.stats().batches==2);
    CHECK(field.remote_cohorts()==(outcome==0?2u:1u));
    CHECK(field.stats().remote==4u-unsigned(outcome!=0));
    CHECK(field.stats().local==unsigned(outcome!=0));
    CHECK(field.link_stats(fast).local==0&&field.link_stats(fast).busy==0);
    snapshot(field,completed,completed_grid,true);
    const auto previous=bus.last;
    // Service discovery and stale pending transmissions until a recovered
    // peer is ready. The next batch must reject prior results on both slots.
    for(unsigned i=312;i<501;++i) { tick(i); bus.service(0); bus.service(1); drain(i); }
    CHECK(field.ready(0)&&field.ready(1)&&field.stats().batches==2);
    tick(501,true); CHECK(field.pending());
    CHECK(bus.arrival(0,previous[0])&&bus.arrival(1,previous[1])); drain(501);
    CHECK(field.pending()&&field.stats().batches==2);
    snapshot(field,completed,completed_grid,true);
    bus.service(slow); drain(502); CHECK(field.pending());
    snapshot(field,completed,completed_grid,true);
    bus.service(fast); drain(503);
    CHECK(!field.pending()&&field.stats().batches==3&&field.remote_cohorts()==2);
    CHECK(field.stats().remote+field.stats().local==6);
    snapshot(field,Job{3,1024,64,12345,34567},local_cohorts(cohorts(3,12345,34567)),true);
}
int main() {
    for(uint32_t base: {1000u,0xffffff00u})
        for(unsigned slow=0;slow<2;++slow)
            for(unsigned outcome=0;outcome<3;++outcome) exercise(slow,outcome,base);
    std::cout<<"PASS multi queue fault cases=12 checks="<<checks<<'\n';
}
