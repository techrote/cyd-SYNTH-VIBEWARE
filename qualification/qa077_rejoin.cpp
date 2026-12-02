#include <link.hpp>
#include <cstdio>
#include <cstdlib>
using namespace cluster;
static void ck(bool b,const char *msg){if(!b){std::fprintf(stderr,"FAIL %s\n",msg);std::exit(1);}}
int main(){
    constexpr uint32_t epoch=791;
    uint32_t rng=1234567;
    unsigned completed=0;
    for(unsigned n=0;n<240;++n){
        Link link(epoch);Worker worker(epoch);
        Frame reply{};unsigned jobs=0;
        auto send=[&](const Frame& f){View v;ck(parse(f,v),"tx format");if(v.kind==Kind::job)++jobs;reply=worker.receive(f);return true;};
        uint32_t t=0xfffffff0u+n;
        auto job=[&](){return Job{random(rng),uint16_t(1+random(rng)%512),uint16_t(1+random(rng)%64),uint16_t(random(rng)),uint16_t(random(rng))};};
        const Job a=job(),b=job(),c=job();
        ck(link.tick(t,send)==Completion::none,"hello"); const auto ready=reply;
        ck(link.start(a,t,30,send),"local start");
        if(n%4==0) { // wrong capability cannot admit
            Frame bad=ready;bad.bytes[header]^=1;
            ck(link.receive(bad,t)==Completion::local&&!link.ready(),"bad capability");
            ck(link.receive(ready,t)==Completion::none&&link.ready(),"idle ready");
        } else if(n%4==1) {
            link.disconnect();ck(link.receive(ready,t)==Completion::local&&!link.ready(),"cancel while pending");
            ck(link.tick(t,send)==Completion::none,"new hello");
            ck(link.receive(reply,t)==Completion::none&&link.ready(),"fresh idle ready");
        } else {
            ck(link.receive(ready,t)==Completion::local,"local completion");
            ck(link.ready(),"busy local READY restores offload");
        }
        ck(link.grid()==compute(a)&&!link.pending()&&link.stats.local==1,"first exact");
        ck(link.start(b,++t,30,send)&&jobs==1,"next offloaded");const auto result=reply;
        ck(link.receive(ready,t)==Completion::none&&link.pending(),"duplicate READY cannot finish remote");
        if(n%2==0){
            ck(link.receive(result,t+29)==Completion::remote,"before deadline");
            ck(link.stats.remote==1&&link.stats.local==1,"remote account");
        }else{
            ck(link.receive(result,t+30)==Completion::local,"at deadline local");
            ck(!link.ready()&&link.stats.remote==0&&link.stats.local==2,"deadline account");
        }
        ck(link.grid()==compute(b)&&!link.pending(),"second exact");
        ck(link.receive(result,t+31)==Completion::none,"duplicate completion");
        if(!link.ready()){
            ck(link.tick(t+31,send)==Completion::none,"retry discovery");
            const auto rejoin=reply;
            ck(link.start(c,t+31,30,send),"third local");
            ck(link.receive(rejoin,t+31)==Completion::local&&link.ready(),"rejoin during fallback");
        }else{
            ck(link.start(c,t+31,30,send),"third remote");
            ck(link.receive(reply,t+31)==Completion::remote,"third remote completion");
        }
        ck(link.grid()==compute(c)&&!link.pending()&&link.stats.local+link.stats.remote==3,"three exact completions");
        completed+=3;
    }
    std::printf("PASS 240 independent varying-workload trials, %u exact completions, wrap, malformed capability, cancellation and deadline boundary\n",completed);
}
