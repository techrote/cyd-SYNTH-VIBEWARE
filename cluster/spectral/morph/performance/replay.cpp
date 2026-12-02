#include "performance.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>
using namespace morph;
using namespace morph::performance;
static Reply full(const Request& q){Job j;assert(j.start(q));while(!j.step()){}return j.result;}
static void write_wav(const char* path,const std::vector<int16_t>& pcm){
    std::ofstream f(path,std::ios::binary);assert(f);auto w16=[&](unsigned v){uint8_t b[2];put16(b,uint16_t(v));f.write(reinterpret_cast<char*>(b),2);};auto w32=[&](uint32_t v){uint8_t b[4];put32(b,v);f.write(reinterpret_cast<char*>(b),4);};
    f.write("RIFF",4);w32(36+uint32_t(pcm.size()*2));f.write("WAVEfmt ",8);w32(16);w16(1);w16(1);w32(24000);w32(48000);w16(2);w16(16);f.write("data",4);w32(uint32_t(pcm.size()*2));for(auto v:pcm)w16(uint16_t(v));assert(f);
}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    Panel p(123);p.remote(true);Request sent{};auto send=[&](const Request& q){sent=q;return true;};
    assert(p.touch({12,64,94,192}));p.tick(0,send);const auto old=full(sent);
    p.release();assert(p.touch({170,250,125,192}));assert(p.receive(old,100));p.tick(100,send);assert(!p.sounding());assert(p.discarded==1);const auto fresh=full(sent);assert(fresh!=old);assert(!p.receive(old,101));assert(p.receive(fresh,102));p.tick(102,send);assert(p.sounding());
    int16_t buf[256];p.render(buf,256);p.release();p.render(buf,256);for(unsigned i=128;i<256;++i)assert(buf[i]==0);
    // A release while computation is waiting must also invalidate a late result.
    assert(p.touch({1,2,90,256}));p.tick(1000,send);const auto stale=full(sent);p.release();assert(p.receive(stale,1001));p.tick(1001,send);assert(!p.sounding());p.render(buf,256);for(auto v:buf)assert(v==0);
    // Gesture validation; refused enqueue falls back immediately without lease.
    assert(!p.touch({256,0,90,256}));assert(!p.touch({0,0,44,256}));assert(!p.touch({0,0,94,257}));assert(p.touch({80,100,94,180}));p.tick(2000,[](const Request&){return false;});assert(p.state()==State::local);for(unsigned i=0;i<24;++i)p.tick(2001+i,send);assert(p.sounding());
    // Ready result that ages out before consumption must schedule a fresh job.
    Panel c(123);c.remote(true);assert(c.touch({10,10,94,192}));c.tick(0,send);auto delayed=full(sent);assert(c.receive(delayed,10));c.tick(25000,send);assert(c.expired==1&&c.state()==State::waiting&&!c.sounding());
    assert(u32(sent.data()+8)==2);c.lost();for(unsigned i=0;i<24;++i)c.tick(25001+i,send);assert(c.sounding());
    // Pitch/level-only changes reuse the admitted spectrum, and XY bursts coalesce.
    assert(c.touch({10,10,130,128}));c.tick(25100,send);assert(c.state()==State::idle);assert(c.touch({20,20,130,128}));c.tick(25101,send);auto in_flight=full(sent);assert(c.touch({30,30,130,128}));assert(c.touch({240,240,130,128}));assert(c.receive(in_flight,25102));c.tick(25102,send);assert(u32(sent.data()+8)==4&&sent[20]==16&&sent[22]==60);
    // Actual core computation and PCM, deterministic modeled remote delivery.
    Panel a(77),b(77);b.remote(true);std::vector<int16_t> pcm;pcm.reserve(24000*6);Request req{};Reply response{};bool pending=false;unsigned submitted=0;uint32_t reply_time=0;int16_t left[128],right[128];
    for(unsigned block=0;block<1125;++block){
        const uint32_t now=uint32_t(uint64_t(block)*128*1000000/24000);
        if(block%75==0){Controls c{(block*7)%256,(block*13)%256,55+(block/75%5)*20,216};assert(a.touch(c)&&b.touch(c));}
        if(block%75==65){a.release();b.release();}
        // Multiple bounded control steps per audio block; remote response arrives or lease expires.
        for(unsigned slice=0;slice<32;++slice){const uint32_t t=now+slice*160;
            if(pending&&int32_t(t-reply_time)>=0){assert(b.receive(response,t));pending=false;}
            a.tick(t,[](const Request&){return false;});
            b.tick(t,[&](const Request&q){req=q;++submitted;if(submitted%3==0)return false; if(submitted%3==1){response=full(req);pending=true;reply_time=t+640;}return true;});
        }
        a.render(left,128);b.render(right,128); // Different admission times may cause different transient PCM, compare settled blocks.
        if(block%75>=4&&block%75<65)for(unsigned i=0;i<128;++i)assert(left[i]==right[i]);
        if(block%75>=67)for(auto v:right)assert(v==0);
        pcm.insert(pcm.end(),right,right+128);
    }
    assert(b.remote_count&&b.local_count&&b.expired==0);write_wav(argv[1],pcm);
    std::printf("PASS release/repress, late reply, invalid controls, enqueue refusal, silent loss, settled PCM equivalence, release silence; remote=%u local=%u expired=%u panel_bytes=%zu samples=%zu\n",b.remote_count,b.local_count,b.expired,sizeof(Panel),pcm.size());
}
