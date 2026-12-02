#include "cooperative.hpp"
#include <cassert>
#include <iostream>
using C=cyd_dma::experimental::Cooperative;
using R=C::Result;
struct Model {
    unsigned q=3; std::uint64_t now=0;
    bool rollback=false; unsigned produce_cost=100;
    bool running(){return true;} bool failed(){return false;}
    unsigned queued(){return q;} std::uint64_t now_us(){return now;}
    bool produce(){++q;now+=produce_cost;return true;}
    bool touch(){now+=20;return true;}
    bool raster(unsigned,unsigned){now+=30;return true;}
    bool transfer(unsigned,unsigned){if(rollback)--now;else now+=40;return true;}
};
int main(){
    constexpr C::Budget b{1000,500,1500,1500,500};
    {Model a; C c(b); assert(c.step(a,true)==R::progress);
     const auto& s=c.stats(); assert(s.audio.calls==1&&s.audio.timed_calls==1&&s.audio.total_us==100);
     assert(s.audio.admission_checks==1&&s.audio.minimum_admission_slack_us==14499);
     assert(s.touch.total_us==20&&s.raster.total_us==30&&s.transfer.total_us==40);
     assert(s.transfer.minimum_admission_slack_us==18332&&s.min_queue==3);
     a.q=3;assert(c.step(a,true)==R::progress);assert(s.audio.total_us==200&&s.audio.maximum_us==100&&s.audio.timed_calls==2);}
    {Model a; a.q=0; C c(b); assert(c.step(a,true)==R::pressure);
     const auto& m=c.stats().audio;assert(m.admission_checks==1&&m.admission_denied==1&&m.minimum_admission_slack_us==-1500&&m.calls==0);}
    {Model a; a.q=4; auto exact=b; exact.transfer=19832; C c(exact);
     assert(c.step(a,false)==R::pressure&&c.pending_strip());
     const auto& m=c.stats().transfer;assert(m.admission_denied==1&&m.minimum_admission_slack_us==0&&m.visual_denied==0&&m.calls==0);}
    {Model a; C c(b);unsigned decisions=0;assert(c.step(a,false,[&](unsigned){return ++decisions==1;})==R::pressure);
     assert(c.pending_strip()&&c.stats().transfer.visual_denied==1&&c.stats().transfer.admission_denied==0);
     assert(c.step(a,false)==R::progress&&c.stats().raster.calls==1&&c.stats().transfer.calls==1);}
    {Model a; a.rollback=true; C c(b);assert(c.step(a,false)==R::overrun);
     const auto& m=c.stats().transfer;assert(m.calls==1&&m.overruns==1&&m.timed_calls==0&&m.total_us==0);}
    {Model a; a.produce_cost=1001; C c(b);assert(c.step(a,false)==R::overrun);
     const auto& m=c.stats().audio;assert(m.overruns==1&&m.timed_calls==1&&m.total_us==1001&&m.maximum_us==1001);}
    std::cout<<"PASS queue margin, pressure attribution, retained strip, elapsed totals, overrun and reversed clock; model time only; sizeof Stats="<<sizeof(C::Stats)<<'\n';
}
