#include "link.hpp"
#include <cstdlib>
#include <iostream>
using namespace cluster;
static void check(bool pass,const char* what) {
    if(!pass) { std::cerr<<"FAIL "<<what<<'\n'; std::exit(1); }
}
int main() {
    constexpr uint32_t epoch=91;
    for(unsigned scenario=0;scenario<5;++scenario) {
        Link link(epoch); Worker worker(epoch), foreign(epoch+1);
        Frame response{};
        unsigned jobs=0;
        auto send=[&](const Frame& f) {
            View v; check(parse(f,v),"valid transmission");
            if(v.kind==Kind::job) ++jobs;
            response=worker.receive(f); return true;
        };
        const Job j{42,512,64,12345,54321};
        uint32_t now=0xfffffff0u;
        // READY arrives after the scheduler has already selected local fallback.
        check(link.tick(now,send)==Completion::none,"discovery tick");
        const Frame ready=response; response={};
        check(ready.size!=0,"worker READY");
        if(scenario==4) link.disconnect(); // explicitly canceled discovery
        check(link.start(j,now,30,send),"start local fallback");
        Frame incoming=ready;
        if(scenario==1) incoming=foreign.receive(frame(Kind::hello,epoch+1,0));
        if(scenario==2) incoming.bytes[header]^=1;
        if(scenario==3) incoming=encode_grid(epoch,1,compute(j));
        check(link.receive(incoming,now)==Completion::local,"complete local exactly once");
        check(link.grid()==compute(j)&&link.stats.local==1&&!link.pending(),"local result exact");
        check(link.ready()==(scenario==0),"READY admission while local pending");
        if(scenario==4) {
            check(link.tick(now,send)==Completion::none,"restart discovery after disconnect");
            check(response.size!=0,"fresh READY");
        }
        if(scenario!=0) {
            check(link.receive(ready,now)==Completion::none&&link.ready(),"valid idle READY");
        }
        check(link.receive(ready,now)==Completion::none,"duplicate READY no completion");
        check(link.start(j,++now,30,send)&&jobs==1,"next job offloaded");
        const Frame result=response;
        check(link.receive(ready,now)==Completion::none&&link.pending(),"READY cannot finish remote job");
        check(link.receive(result,now)==Completion::remote,"remote result accepted");
        check(link.grid()==compute(j)&&link.stats.remote==1&&link.stats.local==1,"remote result exact");
        check(link.receive(result,now)==Completion::none,"duplicate result ignored");
        // Repeated remote loss and reconnect: timeout across uint32 wrap.
        for(unsigned i=0;i<32;++i) {
            check(link.start(j,++now,30,send),"start remote before loss");
            now+=30;
            check(link.tick(now,send)==Completion::local&&!link.ready(),"deadline local fallback");
            const Frame rejoin=response;
            check(link.start(j,now,30,send),"start local during rejoin");
            check(link.receive(rejoin,now)==Completion::local&&link.ready(),"READY restores offload during fallback");
            check(link.start(j,++now,30,send),"resume offload");
            check(link.receive(response,now)==Completion::remote&&link.grid()==compute(j),"resumed result exact");
        }
        check(link.stats.local==65&&link.stats.remote==33,"completion accounting");
    }
    std::cout<<"PASS five READY admission scenarios, 160 loss/rejoin cycles, exact output and completion accounting\n";
}
