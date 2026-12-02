#include "running_window.hpp"
#include <cassert>
#include <iostream>
using W=cyd_dma::experimental::RunningWindow;
using R=W::Result;
struct Model {
    W::Time now=0; unsigned gen=0,q=4,scans=0,cancels=0,polls=0,rows=0,renders=0;
    bool run=true,fault=false,valid_touch=true,allow_cancel=true,fail_transfer=false,lease_fail=false;
    unsigned scan_cost=100, raster_cost=100, transfer_cost=100,poll_cost=0;
    bool running(){return run;} bool failed(){return fault;} unsigned generation(){return gen;}
    unsigned queued(){return q;} W::Time now_us(){return now;}
    bool produce(){++q;now+=100;return true;}
    bool touch(W::Time deadline){++scans;now+=scan_cost;return valid_touch&&now<deadline;}
    bool raster(unsigned,unsigned){++renders;now+=raster_cost;return true;}
    bool transfer(unsigned,unsigned){++rows;now+=transfer_cost;return !fail_transfer;}
    bool cancel(){++cancels;run=false;++gen;if(!allow_cancel)fault=true;return allow_cancel;}
    bool poll_lease(bool healthy){++polls;now+=poll_cost;if(!healthy||lease_fail)fault=true;return healthy&&run&&!fault;}
};
int main(){
    constexpr cyd_dma::experimental::Cooperative::Budget b{1000,500,1500,6000,500};
    // Missed inactive interval must drop retained pixels and restart at row 0.
    {Model a;W w(b,2000,10000);assert(w.step(a,0).renew);assert(w.next_row()==8);
     ++a.gen;a.now=2000;
     assert(w.step(a,2000).renew);assert(w.next_row()==8&&w.stats().frames==0&&a.scans==2);}
    {Model a;auto large=b;large.transfer=22000;W w(large,2000,10000);
     assert(w.step(a,0).result==R::pressure&&w.pending_strip()&&a.renders==1);
     assert(w.step(a,0).result==R::pressure&&a.renders==1);
     ++a.gen;a.now=2000;assert(w.step(a,2000).result==R::pressure&&a.renders==2&&w.pending_strip());
     assert(w.previous_stats().raster.calls==1);}
    // Producer pressure must not extend acquisition validity or allow renewal before first scan.
    {Model a;W w(b,2000,10000);a.q=0;auto o=w.step(a,0);assert(o.result==R::pressure&&!o.renew&&a.scans==0);
     a.now=9999;assert(w.step(a,0).result==R::pressure);a.now=10000;
     o=w.step(a,0);assert(o.result==R::cancelled&&!o.renew&&a.cancels==1&&!a.run);}
    // Stale first invocation: actual arm time, not first service time.
    {Model a;W w(b,2000,10000);a.now=10000;assert(w.step(a,0).result==R::cancelled&&a.scans==0);}
    // Invalid touch is cancelled, not synthetic release; denial latches fault.
    for(bool allow:{false,true}){Model a;W w(b,2000,10000);a.valid_touch=false;a.allow_cancel=allow;
      auto o=w.step(a,0);assert(o.result==(allow?R::cancelled:R::fault)&&!o.renew&&a.cancels==1&&a.rows==0);
      if(!allow)assert(w.step(a,0).result==R::fault&&a.cancels==1);}
    // Late scan inside its individual operation budget still cannot extend an expired acquisition lease.
    {Model a;W w(b,2000,10000);assert(w.step(a,0).renew);a.now=9900;a.scan_cost=100;
     auto o=w.step(a,0);assert(o.result==R::cancelled&&!o.renew&&a.rows==1);}
    // A visual operation that cannot fit must defer, but actual expiry still cancels.
    {Model x;W short_gap(b,100,200);x.raster_cost=150;
     auto o=short_gap.step(x,0);assert(o.result==R::pressure&&o.renew&&x.rows==0&&x.renders==0);
     x.now=200;assert(short_gap.step(x,0).result==R::cancelled&&x.cancels==1);}
    // Fault/overrun/lease refusal: no renewal and one cancellation.
    for(unsigned mode=0;mode<3;++mode){Model a;W w(b,2000,10000);
      a.fail_transfer=mode==0;a.raster_cost=mode==1?1501:100;a.lease_fail=mode==2;
      auto o=w.step(a,0);assert(o.result==R::fault&&!o.renew&&a.cancels==1&&a.fault);
      assert(w.step(a,0).result==R::fault&&a.cancels==1);}
    {Model a;W w(b,2000,10000);a.poll_cost=10000;auto o=w.step(a,0);
     assert(o.result==R::cancelled&&!o.renew&&a.cancels==1);}
    {Model a;W w(b,2000,10000);assert(w.step(a,0).renew);a.now=0;assert(w.step(a,0).result==R::fault);}
    std::cout<<"PASS running-window generation restart, missed/late acquisition, cancellation denial, fault/overrun/lease latch, clock rollback\n";
}
