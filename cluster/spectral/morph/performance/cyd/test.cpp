#include "panel.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace morph::performance;
using namespace morph::performance::cyd;
using Buffer=std::array<int16_t,128>;
static bool silent(const Buffer& a){return std::all_of(a.begin(),a.end(),[](auto v){return v==0;});}
static void compute(Surface& s,uint32_t t){for(unsigned i=0;i<26;++i)s.service(t+i*250);}
static void image(const View& v,const char* file){
    std::ofstream f(file,std::ios::binary);f<<"P6\n320 240\n255\n";
    std::array<uint16_t,320*8> strip{};
    for(unsigned y=0;y<240;y+=8){assert(Surface::raster(v,y,8,strip.data()));for(auto c:strip){const char rgb[]={char(((c>>11)&31)*255/31),char(((c>>5)&63)*255/63),char((c&31)*255/31)};f.write(rgb,3);}}
    assert(f.good());
}
int main(int argc,char** argv){
    Surface s(123);Panel oracle(123);Buffer a{},b{};
    s.contact(true,270,20,0);s.contact(true,100,80,100);compute(s,100);s.pcm(a.data());assert(silent(a)&&s.spectra()==0);oracle.render(b.data(),b.size()); // slider drag never plays
    assert(s.snapshot().pitch==148);s.contact(false,0,0,7000);
    s.contact(true,270,110,7500);s.contact(false,0,0,7600);assert(s.snapshot().level==191);
    const uint32_t t=UINT32_MAX-7000;
    s.contact(true,100,80,t);oracle.touch({100*255/239,255-80*255/175,148,191});
    for(unsigned i=0;i<26;++i){s.service(t+i*250);oracle.tick(t+i*250,[](const morph::Request&){return false;});}
    s.pcm(a.data());oracle.render(b.data(),b.size());assert(a==b&&!silent(a));
    s.pcm(a.data());oracle.render(b.data(),b.size());assert(a==b);assert(s.snapshot().wave==a);
    auto v=s.snapshot();if(argc==2)image(v,argv[1]);
    std::array<uint16_t,320*8+2> p{};p.fill(0xdead);std::array<uint16_t,320> row{};
    for(unsigned y=0;y<240;y+=8){assert(Surface::raster(v,y,8,p.data()+1));assert(p.front()==0xdead&&p.back()==0xdead);for(unsigned i=0;i<8;++i){assert(Surface::raster(v,y+i,1,row.data()));assert(std::equal(row.begin(),row.end(),p.begin()+1+i*320));}}
    assert(!Surface::raster(v,239,2,p.data())&&!Surface::raster(v,0,9,p.data())&&!Surface::raster(v,0,1,nullptr));
    s.service(t+29999);assert(s.snapshot().active);s.service(t+30000);assert(!s.snapshot().active);s.pcm(a.data());s.pcm(a.data());assert(silent(a));
    s.contact(true,120,90,t+30100);compute(s,t+30100);assert(!s.snapshot().active&&s.spectra()==1); // no silent re-arm on stale held contact
    s.contact(false,0,0,t+37000);s.contact(true,120,90,t+38000);compute(s,t+38000);s.pcm(a.data());assert(!silent(a));
    s.contact(true,250,220,t+45000);s.pcm(a.data());s.pcm(a.data());assert(silent(a));
    s.contact(true,100,80,t+46000);compute(s,t+46000);assert(!s.snapshot().active);
    s.contact(false,0,0,t+53000);s.contact(true,100,80,t+54000);compute(s,t+54000);s.pcm(a.data());assert(!silent(a));
    s.cancel();s.contact(true,100,80,t+61000);compute(s,t+61000);s.pcm(a.data());s.pcm(a.data());assert(silent(a)&&!s.snapshot().active);
    s.contact(false,0,0,t+68000);s.contact(true,100,80,t+69000);compute(s,t+69000);s.pcm(a.data());assert(!silent(a));
    s.contact(true,320,80,t+76000);s.pcm(a.data());s.pcm(a.data());assert(silent(a));
    std::puts("PASS calibrated controls, exact Panel PCM, strip partitions/canaries, timer wrap, lost contact, mute drag, cancel, invalid coordinate, rearm");
}
