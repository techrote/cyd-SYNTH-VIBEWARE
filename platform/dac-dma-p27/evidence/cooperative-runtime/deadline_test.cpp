#include "running_window.hpp"
#include <cassert>
#include <iostream>
using W=cyd_dma::experimental::RunningWindow;
using R=W::Result;
struct Model {
    W::Time now=0; unsigned gen=0,q=4,scans=0,cancels=0,polls=0,transfers=0,rasters=0,produces=0;
    bool run=true,fault=false;
    unsigned scan_cost=100,raster_cost=100,transfer_cost=100,produce_cost=100;
    bool running(){return run;} bool failed(){return fault;} unsigned generation(){return gen;}
    unsigned queued(){return q;} W::Time now_us(){return now;}
    bool produce(){++produces;++q;now+=produce_cost;return true;}
    bool touch(W::Time deadline){++scans;now+=scan_cost;return now<deadline;}
    bool raster(unsigned,unsigned){++rasters;now+=raster_cost;return true;}
    bool transfer(unsigned,unsigned){++transfers;now+=transfer_cost;return true;}
    bool cancel(){++cancels;run=false;++gen;return true;}
    bool poll_lease(bool healthy){++polls;if(!healthy)fault=true;return healthy&&run&&!fault;}
};
int main(int argc,char**){
    constexpr cyd_dma::experimental::Cooperative::Budget b{1000,500,1500,6000,500};
    // Audio reserve admits a 6 ms transfer, but acquisition expires at 10 ms.
    // A scan is not scheduled until 8 ms. Retain the raster, then resume after scan.
    Model a;W w(b,8000,10000);assert(w.step(a,0).renew);assert(a.transfers==1);
    a.now=6000;a.transfer_cost=4000;
    const auto late=w.step(a,0);
    if(argc>1){assert(late.result==R::cancelled&&a.cancels==1&&a.transfers==2);std::cout<<"BASELINE: visual transfer crossed acquisition deadline and cancelled running audio\n";return 0;}
    assert(late.result==R::pressure&&late.renew&&a.cancels==0&&a.transfers==1&&a.rasters==2&&w.pending_strip());
    a.now=8000;assert(w.step(a,0).renew);assert(a.scans==2&&a.transfers==2&&a.rasters==2&&!w.pending_strip()&&a.cancels==0);
    // Raster itself must defer when there is not sufficient remaining slack.
    {Model x;W z(b,9000,10000);assert(z.step(x,0).renew);x.now=8500;const auto o=z.step(x,0);assert(o.result==R::pressure&&x.rasters==1&&x.transfers==1);}
    // Producer remains first even if visual work cannot fit.
    {Model x;W z(b,8000,10000);assert(z.step(x,0).renew);x.now=6000;x.q=3;assert(z.step(x,0).result==R::pressure&&x.produces==1&&x.q==4);}
    // Real missed acquisition still cancels, including a permanently inadmissible visual budget.
    {Model x;W z(b,8000,10000);assert(z.step(x,0).renew);x.now=10000;assert(z.step(x,0).result==R::cancelled&&x.cancels==1);}
    // A transfer exceeding its declared bound is still terminal, not merely deferred.
    {Model x;W z(b,8000,10000);x.transfer_cost=6001;assert(z.step(x,0).result==R::fault&&x.cancels==1&&x.fault);}
    std::cout<<"PASS visual deadline admission, pending strip resume, audio priority, real expiry, overrun containment\n";
}
