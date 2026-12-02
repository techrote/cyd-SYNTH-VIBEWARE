#include "voice.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>
using namespace morph;
using voice::Voice;
Request gesture(unsigned seq){Request q{};head(q.data(),1,123,seq,20);for(unsigned i=0;i<4;++i){q[16+i]=uint8_t(seq*(i+3));q[20+4*i]=uint8_t(4+i*3+seq/40);q[21+4*i]=uint8_t(1+i);q[22+4*i]=uint8_t((seq%40)*64/39);q[23+4*i]=uint8_t(240-i*30);}return q;}
Reply full(unsigned seq){Job j;assert(j.start(gesture(seq)));while(!j.step()){}return j.result;}
void le(std::ofstream& f,uint32_t x,unsigned n){for(unsigned i=0;i<n;++i)f.put(char(uint8_t(x>>(8*i))));}
void wav(const char* path,const std::vector<int16_t>& pcm){std::ofstream f(path,std::ios::binary);const auto bytes=uint32_t(pcm.size()*2);f.write("RIFF",4);le(f,36+bytes,4);f.write("WAVEfmt ",8);le(f,16,4);le(f,1,2);le(f,1,2);le(f,Voice::rate,4);le(f,Voice::rate*2,4);le(f,2,2);le(f,16,2);f.write("data",4);le(f,bytes,4);for(auto s:pcm)le(f,uint16_t(s),2);assert(f);}
int main(int argc,char** argv){
    if(argc!=3)return 2;
    Voice a,b;
    auto r=full(1),bad=r;put16(bad.data()+H,65535);assert(!a.spectrum(bad));assert(!a.spectrum(r,257));assert(!a.pitch(44)&&!a.pitch(181));assert(a.sample()==0&&b.sample()==0);
    assert(a.spectrum(r)&&b.spectrum(r));for(unsigned i=0;i<128;++i)assert(a.sample()==b.sample());assert(a.settled());
    auto c=a;assert(a.spectrum(full(2)));assert(a.sample()==c.sample()); // Retarget starts from current audible amplitude and phase.
    a.mute();for(unsigned i=0;i<128;++i)a.sample();assert(a.settled());for(unsigned i=0;i<1024;++i)assert(a.sample()==0);
    // Exact kernel-to-voice witness against previously captured native UDP/fallback spectra.
    std::ifstream frames(argv[1],std::ios::binary);assert(frames);Voice local,remote;std::vector<int16_t> pcm;int peak=0;int64_t dc=0;
    const unsigned notes[]={94,112,141,168};
    for(unsigned seq=1;seq<=120;++seq){Reply recv{};frames.read(reinterpret_cast<char*>(recv.data()),recv.size());assert(frames&&recv==full(seq));assert(local.pitch(notes[(seq-1)/30])&&remote.pitch(notes[(seq-1)/30]));assert(local.spectrum(full(seq))&&remote.spectrum(recv));int16_t x[1200],y[1200];local.render(x,1200);for(unsigned i=0;i<1200;){unsigned n=std::min(37u,1200-i);remote.render(y+i,n);i+=n;}assert(std::equal(x,x+1200,y));for(auto s:x){peak=std::max(peak,std::abs(int(s)));dc+=s;pcm.push_back(s);}}
    assert(frames.peek()==EOF);local.mute();for(unsigned i=0;i<256;++i)pcm.push_back(local.sample());for(unsigned i=128;i<256;++i)assert(pcm[pcm.size()-256+i]==0);assert(peak>100&&peak<=int(Voice::peak_budget));wav(argv[2],pcm);
    // Worst-case dense spectrum, rapid retargeting and headroom.
    Reply dense{};head(dense.data(),2,1,1,2*B);for(unsigned i=0;i<B;++i)put16(dense.data()+H+2*i,32767);Voice v;assert(v.pitch(180)&&v.spectrum(dense));int16_t block[128];std::vector<double> us;int max_dense=0;uint64_t digest=0;
    for(unsigned j=0;j<2000;++j){if(j%19==0)assert(v.spectrum(dense,j%256));const auto t=std::chrono::steady_clock::now();v.render(block,128);const auto end=std::chrono::steady_clock::now();us.push_back(std::chrono::duration<double,std::micro>(end-t).count());for(auto s:block){max_dense=std::max(max_dense,std::abs(int(s)));digest+=uint16_t(s);}}
    assert(max_dense<=int(Voice::peak_budget));std::sort(us.begin(),us.end());std::printf("PASS 120 local/UDP-replay spectra and exact PCM across block partitions; mute, bounds, continuity; voice=%zu bytes peak=%d dense_peak=%d dc=%.3f dense128_p50_us=%.3f p95_us=%.3f max_us=%.3f digest=%llu\n",sizeof(Voice),peak,max_dense,double(dc)/144000,us[1000],us[1900],us.back(),static_cast<unsigned long long>(digest));
}
