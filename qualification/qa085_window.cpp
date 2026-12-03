// Independent RunningWindow boundary and cancellation witness; modeled adapter.
#include "running_window.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using W=cyd_dma::experimental::RunningWindow;
using R=W::Result;
struct Adapter {
    W::Time t=100, deadline=0;
    unsigned q=4,gen=1,scans=0,cancels=0,renders=0,transfers=0,polls=0,last_row=999;
    unsigned scan_us=50,poll_us=0;
    bool run=true,fault=false,valid=true,deny=false,lease_fault=false;
    bool running(){return run;} bool failed(){return fault;}
    unsigned generation(){return gen;} unsigned queued(){return q;}
    W::Time now_us(){return t;}
    bool produce(){++q;t+=10;return true;}
    bool touch(W::Time d){deadline=d;++scans;t+=scan_us;return valid&&t<d;}
    bool raster(unsigned y,unsigned){last_row=y;++renders;t+=10;return true;}
    bool transfer(unsigned y,unsigned){assert(y==last_row);++transfers;t+=10;return true;}
    bool cancel(){++cancels;if(deny)return false;run=false;++gen;return true;}
    bool poll_lease(bool healthy){++polls;t+=poll_us;if(!healthy||lease_fault)fault=true;return run&&!fault;}
};
int main(){
    using C=cyd_dma::experimental::Cooperative;
    C::Budget b{100,100,100,100,50};
    // No valid first observation: no renewal even with a fresh lease result.
    {Adapter a;a.q=0;W w(b,200,1000);auto o=w.step(a,100);assert(o.result==R::pressure&&!o.renew&&a.scans==0);a.t=1099;o=w.step(a,100);assert(o.result==R::pressure&&!o.renew);a.t=1100;o=w.step(a,100);assert(o.result==R::cancelled&&!o.renew&&a.cancels==1);}
    // A scan that lands on the old absolute deadline cannot dispatch more work.
    {Adapter a;W w(b,200,1000);assert(w.step(a,100).renew);a.t=1050;auto o=w.step(a,100);assert(a.deadline==1100&&o.result==R::cancelled&&!o.renew&&a.transfers==1);}
    // Even if the generation changes without observing the inactive interval, drop pending pixels.
    {Adapter a;auto slow=b;slow.transfer=22000;W w(slow,200,1000);assert(w.step(a,100).result==R::pressure&&w.pending_strip()&&a.renders==1);a.t=400;++a.gen;assert(w.step(a,400).result==R::pressure&&a.renders==2&&a.last_row==0&&w.previous_stats().raster.calls==1);}
    // Lease poll crosses the deadline: return cancellation, not a stale renewal.
    {Adapter a;W w(b,200,1000);a.poll_us=1000;auto o=w.step(a,100);assert(o.result==R::cancelled&&!o.renew&&a.cancels==1);}
    // Isolation refusal and lease fault are terminal; no repeated cancellation.
    for(bool refusal:{false,true}){Adapter a;W w(b,200,1000);a.deny=refusal;a.valid=!refusal;a.lease_fault=!refusal;auto o=w.step(a,100);assert(o.result==R::fault&&!o.renew&&a.cancels==1);unsigned polls=a.polls;assert(w.step(a,100).result==R::fault&&a.cancels==1&&a.polls==polls);}
    // Unrepresentable absolute deadline and arm timestamp changes fail closed.
    {Adapter a;a.t=std::numeric_limits<W::Time>::max()-999;W w(b,200,1000);assert(w.step(a,a.t).result==R::fault&&a.scans==0);}
    {Adapter a;W w(b,200,1000);assert(w.step(a,100).renew);assert(w.step(a,101).result==R::fault);}
    std::cout<<"PASS pressure, deadline boundary, generation invalidation, late lease, isolation refusal, terminal latch, overflow and arm identity\n";
}
