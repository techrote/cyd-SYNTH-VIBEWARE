#include "dma_session.hpp"
#include "lease_monitor.hpp"
#include "panel.hpp"
#include <cassert>
#include <iostream>
using namespace cyd_dma;
int main(){
    Session s; LeaseMonitor monitor(s,0); grimoire::Engine e;grimoire::Touch touch(e);
    grimoire::PanelRaster raster;std::array<std::uint16_t,320*4> pixels{};
    std::array<std::array<std::uint8_t,256>,4> dma{};std::array<std::int16_t,128> pcm{};
    unsigned frames=0, renew=0, blocks=0, nonneutral=0;std::uint32_t digest=2166136261u;
    auto eof=[&](unsigned i){s.eof(dma[i%4].data(),256,256,[&](void* b,std::size_t n,const std::uint8_t* data,std::size_t count){assert(b==dma[i%4].data()&&n==256&&count==128);for(unsigned j=0;j<count;++j){dma[i%4][2*j+1]=data[j];nonneutral+=data[j]!=128;}return true;});};
    for(unsigned i=0;i<8;++i){eof(i);assert(!monitor.poll(i*5,false,true));}assert(s.primed());
    e.start_orbit();for(unsigned i=0;i<2;++i){e.process(pcm.data(),128);assert(s.push(pcm.data()));}assert(s.arm(true));
    // Deterministic 5 ms EOF model; actual render and DSP execute, but modeled
    // schedule is not a measurement of target SPI, DAC or interrupt timing.
    for(unsigned i=0;i<1200;++i){
        auto now=40+i*5;
        if(i%60==0){touch.up();touch.down(20+int((i/60)*13),60+int((i/60)*5));raster.begin(grimoire::capture_panel(e,touch));++frames;}
        assert(raster.render(int((i%60)*4),4,pixels.data()));
        for(auto v:pixels)digest=(digest^v)*16777619u;
        eof(i);assert(monitor.poll(now,true,true));++renew;
        assert(!monitor.poll(now,true,true));e.process(pcm.data(),128);assert(s.push(pcm.data()));++blocks;
    }
    assert(!monitor.poll(40+1199*5+20,true,true));assert(s.failed());assert(!s.arm(true));
    Session stalled;LeaseMonitor startup(stalled,0xfffffff0u);assert(!startup.poll(0xfffffff0u+249u,false,true)&&!stalled.failed());assert(!startup.poll(0xfffffff0u+250u,false,true)&&stalled.failed());
    Session unhealthy;LeaseMonitor health(unhealthy,0);assert(!health.poll(1,false,false)&&unhealthy.failed());
    Session forged;LeaseMonitor bad_arm(forged,0);assert(!bad_arm.poll(1,true,true)&&forged.failed());
    Session late;LeaseMonitor late_poll(late,0);
    auto late_eof=[&](unsigned i){late.eof(dma[i%4].data(),256,256,[](auto...){return true;});};
    for(unsigned i=0;i<8;++i){late_eof(i);assert(!late_poll.poll(i*5,false,true));}
    assert(late.primed()&&late.push(pcm.data())&&late.push(pcm.data())&&late.arm(true));
    late_eof(0);assert(late_poll.poll(40,true,true));
    late_eof(1);assert(!late_poll.poll(60,true,true)&&late.failed()); // fresh EOF but late poll
    assert(nonneutral>10000);std::cout<<"PASS "<<frames<<" actual RGB565 frames, "<<blocks<<" DSP blocks, "<<renew<<" fresh-only lease decisions, digest="<<digest<<", nonneutral="<<nonneutral<<", startup rollover, stalled EOF, forged arm, late poll with fresh EOF and unhealthy producer inhibit\n";
}
