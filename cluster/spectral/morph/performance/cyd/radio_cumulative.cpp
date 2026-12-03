// Integration preflight: co-resident portable radio computation and standalone CYD surface.
// Logical time, in-memory transport; no hardware scheduler or radio activation.
#include "panel.hpp"
#include "../../radio/session.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
using namespace morph;
using namespace morph::performance::cyd;
struct Result {
    std::vector<int16_t> pcm;
    std::vector<uint16_t> pixels;
    std::vector<Reply> replies;
    unsigned remote=0,local=0,publications=0,expired=0;
};
static Request request(unsigned seq){
    Request q{}; head(q.data(),1,71,seq,20);
    for(unsigned i=0;i<4;++i){q[16+i]=uint8_t(seq*17+i*9);q[20+4*i]=uint8_t(2+seq+i*3);q[21+4*i]=uint8_t(1+i*2);q[22+4*i]=uint8_t(seq*2);q[23+4*i]=uint8_t(255-i*30);}
    return q;
}
static Result run(bool surface_on,bool radio_on,uint32_t base){
    Surface surface(19); radio::Master master(71);radio::Node node(71);
    Result result; master.enable(true);
    unsigned seq=0;Request q{};
    for(unsigned i=0;i<19000;++i){
        const unsigned elapsed=i*100; const uint32_t now=base+elapsed;
        // Deliberately overlap outage with active musical gestures. Rejoin via fresh challenge.
        const bool connected=elapsed<200000||elapsed>=1300000;
        if(radio_on){
            auto send=[&](const auto& p){if(connected) (void)node.receive(p.data(),p.size(),now);return true;};
            master.poll(now,send);
            if(i==100||i==2100||i==12000||i==15100||i==17600){
                q=request(++seq);assert(master.begin(q,now,send));
            }
            node.step(now,[&](const auto& p){if(connected)(void)master.receive(p.data(),p.size(),now);return true;});
            master.endpoint.step(now);
            Reply reply{};
            if(master.endpoint.take(reply,now)){
                Job oracle;assert(oracle.start(q));while(!oracle.step()){}assert(reply==oracle.result);
                result.replies.push_back(reply);if(master.endpoint.scheduler.remote)++result.remote;else ++result.local;
            }
            assert(master.endpoint.scheduler.state!=State::expired);
        }
        if(surface_on){
            if(i%10==0){const bool held=(elapsed>=10000&&elapsed<700000)||(elapsed>=900000&&elapsed<1700000);surface.contact(held,40+(i/1000)*8,80+(i/1000)*3,now);}
            surface.service(now);
            // Logical block interval only, not a deadline benchmark.
            if(i%53==0){std::array<int16_t,Surface::block> p{};surface.pcm(p.data());result.pcm.insert(result.pcm.end(),p.begin(),p.end());}
            if(i%100==0){std::array<uint16_t,Surface::width*Surface::strip> row{};auto snap=surface.snapshot();for(unsigned top=0;top<Surface::height;top+=Surface::strip){assert(Surface::raster(snap,top,Surface::strip,row.data()));result.pixels.insert(result.pixels.end(),row.begin(),row.end());}}
        }
    }
    if(surface_on){result.publications=surface.spectra();result.expired=surface.expired();assert(result.publications>0);assert(result.expired==0);assert(std::any_of(result.pcm.begin(),result.pcm.end(),[](auto s){return s!=0;}));assert(std::all_of(result.pcm.end()-256,result.pcm.end(),[](auto s){return s==0;}));}
    if(radio_on){assert(result.remote==3&&result.local==2);assert(result.replies.size()==5);}
    return result;
}
int main(){
    for(uint32_t base:{uint32_t(1000),uint32_t(0xffff0000)}){
        auto local=run(true,false,base);auto radio=run(false,true,base);auto both=run(true,true,base);
        assert(local.pcm==both.pcm&&local.pixels==both.pixels&&local.publications==both.publications);
        assert(radio.replies==both.replies&&radio.remote==both.remote&&radio.local==both.local);
        std::printf("base=%u PCM=%zu RGB565=%zu publications=%u remote=%u fallback=%u replies=%zu exact isolated/interleaved; final silence PASS\n",base,both.pcm.size(),both.pixels.size(),both.publications,both.remote,both.local,both.replies.size());
    }
}
