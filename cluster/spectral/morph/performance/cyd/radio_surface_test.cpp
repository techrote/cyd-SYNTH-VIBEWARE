#include "radio_surface.hpp"
#include <cassert>
#include <cstdio>
#include <cstddef>
#include <algorithm>
using namespace morph;
using namespace morph::performance::cyd;
static void replay(uint32_t base){
    RadioSurface app(71);radio::Node node(71);
    unsigned requests=0,replies=0,accepted=0,late=0,failed=0;Reply old{};bool heard=false;
    app.enable(true);
    auto exercise=[&](unsigned first,unsigned last,bool connected,bool enqueue,bool node_step){
        for(unsigned t=first;t<last;t+=100){
            uint32_t now=base+t;
            // Keep actual contacts alive, while changing spectrum at specified moments.
            if(t%1000==0){bool held=t>=10000&&t<1800000;
                unsigned x=t<100000?80:t<300000?120:t<600000?160:t<1100000?200:100;
                app.surface.contact(held,x,80,now);}
            app.service(now,[&](const auto& p){
                if(p.size()==Request{}.size()){++requests;if(!enqueue){++failed;return false;}}
                if(connected){(void)node.receive(p.data(),p.size(),now);}return enqueue;});
            if(node_step)node.step(now,[&](const auto& p){
                if(p.size()==Reply{}.size()){
                    ++replies;std::copy(p.begin(),p.end(),old.begin());
                    if(connected&&app.receive(p.data(),p.size(),now))++accepted;
                }else if(connected)(void)app.receive(p.data(),p.size(),now);
                return true;});
            if(t%5300==0){std::array<int16_t,Surface::block> pcm{};app.surface.pcm(pcm.data());
                heard=heard||std::any_of(pcm.begin(),pcm.end(),[](auto v){return v!=0;});}
        }
    };
    exercise(0,100000,true,true,true);
    assert(app.surface.remote_spectra()==1&&app.surface.spectra()==0&&accepted==1&&heard);
    exercise(100000,300000,false,true,true); // radio blackhole, actual local compute
    assert(app.surface.spectra()==1&&app.surface.remote_spectra()==1);
    if(!app.receive(old.data(),old.size(),base+300000))++late;
    exercise(300000,600000,true,false,true); // enqueue refusal immediate fallback
    assert(app.surface.spectra()==2&&failed==1);
    exercise(600000,1100000,false,true,true); // link down, another local computation
    assert(app.surface.spectra()==3);
    exercise(1100000,1600000,true,true,true); // handshake can rejoin after stale lease
    // Request at 1.1s may already have fallen back while awaiting handshake.
    assert(app.ready(base+1599900));
    app.surface.contact(true,180,90,base+1600000);
    for(unsigned t=1600000;t<1620000;t+=100){uint32_t now=base+t;
        app.service(now,[&](const auto& p){if(p.size()==Request{}.size())++requests;(void)node.receive(p.data(),p.size(),now);return true;});
        node.step(now,[&](const auto& p){if(p.size()==Reply{}.size()){++replies;if(app.receive(p.data(),p.size(),now))++accepted;}else (void)app.receive(p.data(),p.size(),now);return true;});}
    assert(app.surface.remote_spectra()>=2&&late==1);
    app.enable(false);assert(!app.ready(base+1620000));
    app.surface.contact(false,0,0,base+1620000);
    std::array<int16_t,Surface::block> pcm{};
    for(unsigned i=0;i<30;++i)app.surface.pcm(pcm.data());
    assert(std::all_of(pcm.begin(),pcm.end(),[](auto v){return v==0;}));
    assert(app.surface.expired()==0);
    std::printf("base=%u remote=%u local=%u requests=%u replies=%u accepted=%u stale-rejected=%u enqueue-refused=%u final-silence=PASS sizeof surface=%zu connected=%zu lease=%zu\n",base,app.surface.remote_spectra(),app.surface.spectra(),requests,replies,accepted,late,failed,sizeof(Surface),sizeof(RadioSurface),sizeof(radio::MasterLease));
}
static void parity(){
    RadioSurface local(71),remote(71); radio::Node node(71); remote.enable(true);
    unsigned tx=0;std::size_t tx_bytes=0,rx_bytes=0;uint32_t local_pub=0,remote_pub=0;
    for(uint32_t now=1000;now<50000;now+=100){
        if(now%1000==0&&now>=10000){local.surface.contact(true,80,90,now);remote.surface.contact(true,80,90,now);}
        local.service(now,[](const auto&){assert(false);return false;});
        remote.service(now,[&](const auto& p){++tx;tx_bytes+=p.size();(void)node.receive(p.data(),p.size(),now);return true;});
        node.step(now,[&](const auto& p){rx_bytes+=p.size();(void)remote.receive(p.data(),p.size(),now);return true;});
        if(!local_pub&&local.surface.spectra())local_pub=now;
        if(!remote_pub&&remote.surface.remote_spectra())remote_pub=now;
    }
    assert(local.surface.spectra()==1&&remote.surface.remote_spectra()==1);
    const unsigned before=tx;bool heard=false;
    for(unsigned i=0;i<100;++i){std::array<int16_t,Surface::block> a{},b{};local.surface.pcm(a.data());remote.surface.pcm(b.data());assert(a==b);heard=heard||std::any_of(a.begin(),a.end(),[](auto v){return v!=0;});}
    assert(heard&&tx==before);
    std::array<uint16_t,Surface::width*Surface::strip> a{},b{};
    for(unsigned top=0;top<Surface::height;top+=Surface::strip){assert(Surface::raster(local.surface.snapshot(),top,Surface::strip,a.data()));assert(Surface::raster(remote.surface.snapshot(),top,Surface::strip,b.data()));assert(a==b);}
    std::printf("settled identical controls: 12800 PCM samples + 76800 RGB565 pixels exact, no audio-path send; modeled first publication local=%u us remote=%u us; handshake+job application bytes tx=%zu rx=%zu\n",local_pub-10000,remote_pub-10000,tx_bytes,rx_bytes);
}
int main(){replay(1000);replay(0xffff0000u);parity();}
