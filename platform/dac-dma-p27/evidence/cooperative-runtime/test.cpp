#include "cooperative.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
using C=cyd_dma::experimental::Cooperative;
struct Model {
    unsigned q=4, row=0, transfers=0, touches=0, produced=0, eof=0;
    std::uint64_t t=0, next=0; // units of one third microsecond
    unsigned audio_us=1000,touch_us=500,raster_us=1500,transfer_us=1076;
    bool active=true, bad=false, cancel=false, fail_transfer=false, backwards=false;
    std::array<unsigned,8> buffer{};
    bool running()const{return active;} bool failed()const{return bad;} unsigned queued()const{return q;}
    std::uint64_t now_us()const{return backwards?0:t/3;}
    void advance(unsigned us){const auto end=t+3ull*us;while(next<=end){++eof;if(q==0){bad=true;break;}--q;next+=16000;}t=end;}
    bool produce(){advance(audio_us);if(bad)return false;assert(q<4);++q;++produced;return true;}
    bool touch(){advance(touch_us);++touches;if(cancel)active=false;return !bad;}
    bool raster(unsigned y,unsigned n){assert(y==row&&n==8);advance(raster_us);for(unsigned i=0;i<n;++i)buffer[i]=y+i;return !bad;}
    bool transfer(unsigned y,unsigned n){assert(y==row&&n==8);for(unsigned i=0;i<n;++i)assert(buffer[i]==y+i);advance(transfer_us);if(fail_transfer||bad)return false;row=(row+n)%240;++transfers;return true;}
};
int main(){
    constexpr C::Budget b{1000,500,1500,1076,500};
    std::uint64_t frames=0,blocks=0,max_frame=0;
    for(unsigned phase=1;phase<=16000;phase+=125){Model a;a.next=phase;C c(b);for(unsigned f=0;f<100;++f){auto start=a.t;for(unsigned s=0;s<30;++s)assert(c.step(a,s%5==0)==C::Result::progress);if(a.t-start>max_frame)max_frame=a.t-start;}
        assert(!a.bad&&a.transfers==3000&&a.touches==600&&c.stats().frames==100&&c.stats().audio.calls==a.produced&&c.stats().touch.calls==a.touches);frames+=c.stats().frames;blocks+=a.eof;}
    {Model a;a.next=1;C c({1000,500,1500,32280,500});assert(c.step(a,true)==C::Result::pressure);assert(c.pending_strip()&&a.transfers==0&&a.touches==1);assert(c.step(a,true)==C::Result::pressure);assert(c.stats().raster.calls==1&&a.touches==2);}
    {Model a;a.next=1;a.raster_us=1501;C c(b);assert(c.step(a,false)==C::Result::overrun);assert(c.stats().raster.overruns==1&&c.stats().raster.maximum_us==1501&&a.transfers==0);assert(c.step(a,true)==C::Result::overrun);assert(a.touches==0);}
    {Model a;a.next=1;a.cancel=true;C c(b);assert(c.step(a,true)==C::Result::inactive);assert(a.transfers==0&&c.stats().raster.calls==0);}
    {Model a;a.next=1;a.fail_transfer=true;C c(b);assert(c.step(a,false)==C::Result::fault);assert(c.stats().frames==0&&c.next_row()==0);assert(c.step(a,true)==C::Result::fault&&a.touches==0);}
    {Model a;a.next=1;a.q=0;C c(b);assert(c.step(a,true)==C::Result::pressure);assert(a.touches==0&&a.produced==0);}
    {Model a;a.next=1;C c({5333,500,1500,1076,0});assert(c.step(a,true)==C::Result::invalid);assert(a.t==0);}
    {Model a;a.next=1;a.audio_us=5000;a.q=3;C c(b);assert(c.step(a,false)==C::Result::overrun);assert(c.stats().audio.overruns==1&&a.transfers==0);}
    std::cout<<"model frames="<<frames<<" EOF="<<blocks<<" max frame third-us="<<max_frame<<"; oversized transfer, overrun, touch cancellation, transfer failure, empty reserve, invalid bound PASS\n";
}
