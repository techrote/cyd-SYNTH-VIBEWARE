#include "cooperative.hpp"
#include <cassert>
#include <climits>
#include <iostream>
using C=cyd_dma::experimental::Cooperative;
using R=C::Result;
// An independent contract witness, no hardware or real DMA. Queue observations
// may change between admission and operation, as when a refill EOF occurs.
struct Adapter {
 unsigned q=4,rasters=0,transfers=0,touches=0,produces=0,held=UINT_MAX;
 unsigned next=0,transfer_time=1, raster_time=1;
 std::uint64_t t=0; bool active=true,bad=false,cancel=false;
 bool running()const{return active;} bool failed()const{return bad;}
 unsigned queued()const{return q;} std::uint64_t now_us()const{return t;}
 bool produce(){++produces;++q;++t;return true;}
 bool touch(){++touches;++t;if(cancel)active=false;return true;}
 bool raster(unsigned y,unsigned n){assert(n==8&&y==next);++rasters;held=y;t+=raster_time;return true;}
 bool transfer(unsigned y,unsigned n){assert(n==8&&y==held&&y==next);++transfers;next=(next+n)%240;held=UINT_MAX;t+=transfer_time;return true;}
};
int main(){
 // Exact arithmetic boundary: 4*5333=21332. Strict inequality.
 for(unsigned cost: {19831u,19832u,UINT_MAX}) {
  Adapter a; C c({1000,1,1,cost,500});
  const auto r=c.step(a,false);
  if(cost==19831){assert(r==R::progress&&a.transfers==1&&!c.pending_strip());}
  else {assert(r==R::pressure&&a.transfers==0&&c.pending_strip());
   for(unsigned i=0;i<12;++i)assert(c.step(a,true)==R::pressure);
   assert(a.rasters==1&&a.touches==12&&c.next_row()==0);
   a.cancel=true;assert(c.step(a,true)==R::inactive&&!c.pending_strip()&&c.next_row()==0);
  }
 }
 {Adapter a; C c({UINT_MAX,1,1,1,UINT_MAX});assert(c.step(a,true)==R::invalid&&a.t==0);}
 {Adapter a; a.q=5; C c({1000,1,1,1,500});assert(c.step(a,true)==R::fault);a.q=4;assert(c.step(a,true)==R::fault&&a.t==0);}
 {Adapter a; a.q=0; C c({1000,1,1,1,500});assert(c.step(a,true)==R::pressure&&a.t==0);a.q=1;assert(c.step(a,true)==R::progress&&a.produces==3);}
 {Adapter a; a.transfer_time=2; C c({1000,1,1,1,500});assert(c.step(a,false)==R::overrun);assert(c.stats().transfer.overruns==1&&c.next_row()==0);assert(c.step(a,true)==R::overrun&&a.touches==0);}
 {Adapter a; C c({1000,1,1,1,500});for(unsigned i=0;i<90;++i)assert(c.step(a,i%3==0)==R::progress);assert(a.rasters==90&&a.transfers==90&&c.stats().frames==3&&c.next_row()==0);}
 std::cout<<"PASS strict admission, UINT_MAX arithmetic, retained strip/cancellation, queue bounds, overrun latch, frame wrap\n";
}
