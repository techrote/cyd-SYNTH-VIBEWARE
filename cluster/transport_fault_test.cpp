// CYD-CLUSTER-001: standalone portable control-loop fault witness. No radio or audio.
#include "multi.hpp"
#include <cstdlib>
#include <iostream>
using namespace cluster;
static unsigned checks=0;
static void check(bool ok,const char* label) {
    ++checks;
    if(!ok) { std::cerr << "FAIL " << label << " check=" << checks << '\n'; std::exit(1); }
}
static void deadline(uint32_t start,uint32_t budget,uint32_t arrival,bool via_tick) {
    Link link(71); Worker worker(71); Frame reply{};
    bool busy=false; unsigned calls=0,job_calls=0;
    auto send=[&](const Frame& f) {
        ++calls; View v; check(parse(f,v),"outbound frame");
        if(v.kind==Kind::job) ++job_calls;
        if(busy) return false;
        reply=worker.receive(f); return true;
    };
    link.tick(start-1,send); link.receive(reply,start-1);
    check(link.ready(),"negotiated");
    Job job{42,128,32,12345,54321};
    busy=true;
    check(link.start(job,start,budget,send),"start under busy");
    check(!link.start(job,start,budget,send),"reject overlapping start");
    check(link.stats.busy==1&&job_calls==1,"initial busy accounting");
    for(uint32_t dt=1;dt<arrival;++dt) {
        busy=dt<10;
        check(link.tick(start+dt,send,false)==Completion::none,"pending before arrival");
    }
    const unsigned before=calls;
    // Actual response to an accepted retry, retained until the chosen arrival.
    const auto response=reply;
    View v; check(parse(response,v)&&v.kind==Kind::result,"accepted retry response");
    const auto c=via_tick?link.tick(start+arrival,send,false):link.receive(response,start+arrival);
    const bool expired=arrival>=budget;
    check(c==(expired?Completion::local:Completion::remote),"exclusive deadline");
    if(expired) check(calls==before,"no retry at expiration");
    check(!link.pending()&&link.grid()==compute(job),"exact completed grid");
    check(link.stats.remote==unsigned(!expired)&&link.stats.local==unsigned(expired),"one completion");
    check(link.receive(response,start+arrival)==Completion::none,"late duplicate ignored");
    check(link.stats.retries==(arrival-1)/10,"bounded retry cadence");
}
static void permanent_busy(uint32_t now) {
    Link link(81); Worker worker(81); Frame reply{};
    bool busy=true; unsigned calls=0;
    auto send=[&](const Frame& f) {
        ++calls; if(busy) return false;
        reply=worker.receive(f); return true;
    };
    link.tick(now,send); check(calls==1&&!link.ready(),"busy hello");
    link.tick(now+99,send); check(calls==1,"hello throttled");
    busy=false; link.tick(now+100,send); link.receive(reply,now+100);
    check(calls==2&&link.ready(),"hello recovers");
    busy=true; now+=101;
    Job job{17,128,32,2222,3333};
    check(link.start(job,now,30,send),"permanently busy job starts");
    for(uint32_t dt=1;dt<30;++dt)
        check(link.tick(now+dt,send,false)==Completion::none,"permanent busy waits");
    check(link.tick(now+30,send,false)==Completion::local,"permanent busy local timeout");
    check(calls==5&&link.stats.busy==4&&link.stats.retries==2,"bounded total send attempts");
    check(!link.pending()&&!link.ready()&&link.grid()==compute(job),"permanent busy exact fallback");
    check(link.stats.local==1&&link.stats.remote==0,"permanent busy single completion");
}
static void multi_rejoin(unsigned nodes,uint32_t now,bool immediate_reenable) {
    Multi m(nodes,91,92); std::array<Worker,2> workers{{Worker(91),Worker(92)}};
    std::array<Frame,2> replies{},old{};
    unsigned sends=0; bool busy=false;
    auto tx=[&](unsigned slot,const Frame& f) {
        ++sends; if(busy) return false;
        replies[slot]=workers[slot].receive(f); return true;
    };
    auto deliver=[&](){for(unsigned s=0;s<nodes;++s) if(replies[s].size) {
        auto f=replies[s]; replies[s]={}; m.receive(s,f,now); m.receive(s,f,now);
    }};
    m.tick(now,tx); deliver();
    for(unsigned s=0;s<nodes;++s) check(m.ready(s),"peer negotiated");
    auto first=cohorts(7,1234,5678,16);
    check(m.begin(first,25),"first batch"); m.tick(++now,tx); old=replies; replies={};
    const unsigned before=sends;
    m.remote(false); for(unsigned s=0;s<nodes;++s) m.receive(s,old[s],now);
    if(immediate_reenable) m.remote(true);
    busy=true;
    for(unsigned t=0;t<5&&m.active();++t) m.tick(++now,tx);
    check(!m.active()&&m.grid==local_cohorts(first),"disabled in-flight exact fallback");
    check(m.stats.local==2&&m.stats.remote==0&&m.stats.batches==1,"disabled completion counts");
    if(!immediate_reenable) check(sends==before,"no sends while disabled");
    m.remote(true); busy=false; now+=101; m.tick(now,tx); deliver();
    for(unsigned s=0;s<nodes;++s) check(m.ready(s),"rejoined peer");
    auto second=cohorts(8,4321,8765,16);
    check(m.begin(second,25),"second batch"); m.tick(++now,tx);
    for(unsigned s=0;s<nodes;++s) m.receive(s,old[s],now);
    check(m.active()&&m.stats.batches==1,"stale replies do not finish new batch");
    if(nodes==2) { m.receive(0,replies[1],now); m.receive(1,replies[0],now); }
    check(m.stats.remote==0,"wrong epoch/slot ignored");
    deliver();
    for(unsigned t=0;t<5&&m.active();++t) { m.tick(++now,tx); deliver(); }
    check(!m.active()&&m.grid==local_cohorts(second),"rejoined exact remote batch");
    check(m.stats.remote==2&&m.stats.local==2&&m.stats.batches==2,"rejoined counts");
}
int main() {
    for(uint32_t start:{100u,0xfffffff8u}) for(uint32_t budget:{12u,20u,21u,31u}) {
        deadline(start,budget,budget-1,false);
        deadline(start,budget,budget,false);
        deadline(start,budget,budget,true);
    }
    for(uint32_t start:{100u,0xfffffff8u}) permanent_busy(start);
    for(unsigned nodes:{1u,2u}) for(bool immediate:{false,true}) multi_rejoin(nodes,0xfffffff8u,immediate);
    std::cout << "PASS transport fault witness checks=" << checks << " deadline_cases=24 permanent_busy_cases=2 rejoin_cases=4\n";
}
