#include "reaction_sound.hpp"
#include "reaction.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <vector>
namespace snd=cluster::spatial::sound;
static uint32_t reference(const snd::Image& image,unsigned mode,bool enabled){
    if(!enabled)return 0;
    std::array<unsigned,4> sums{},peaks{};
    for(unsigned y=0;y<24;++y)for(unsigned x=0;x<32;++x){
        const unsigned i=(y/12)*2+x/16,v=image[y*32+x];
        sums[i]+=v;if(v>peaks[i])peaks[i]=v;
    }
    uint32_t word=uint32_t(mode&3u)<<24;
    for(unsigned i=0;i<4;++i){
        const unsigned level=(sums[i]/192+peaks[i])/8;
        word|=uint32_t(level)<<(6*i);
    }
    return word;
}
static void require(bool ok,const char* msg){if(!ok){std::cerr<<"FAIL "<<msg<<'\n';std::exit(1);}}
static uint32_t rng=0xa9ef4321u;
static uint32_t next(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
using Fn=uint32_t(*)(const snd::Image&,unsigned,bool);
static uint64_t digest=14695981039346656037ull;
static void mix(uint32_t v){digest=(digest^v)*1099511628211ull;}
static void verify(const snd::Image& p,snd::Voice& a,snd::Voice& b,uint64_t& words,uint64_t& samples){
    for(unsigned mode=0;mode<8;++mode)for(bool enabled:{false,true}){
        const auto old=reference(p,mode,enabled),now=snd::controls(p,mode,enabled);
        require(old==now,"control word");++words;
        const auto x=next()%300,y=next()%300,c=next()%6;
        const auto wa=snd::colour_word(snd::focus_word(old,x,y),c),wb=snd::colour_word(snd::focus_word(now,x,y),c);
        std::array<int16_t,128> pa{},pb{};
        a.render(wa,pa.data(),pa.size());b.render(wb,pb.data(),pb.size());
        require(pa==pb,"PCM mismatch");samples+=pa.size();for(auto s:pa)mix(uint16_t(s));
    }
}
static void bench(Fn f,const std::vector<snd::Image>& images,const char* name){
    constexpr unsigned rounds=1000;uint64_t sum=0;
    const auto start=std::chrono::steady_clock::now();
    for(unsigned j=0;j<rounds;++j)for(const auto& p:images)sum+=f(p,j&3u,true);
    const auto end=std::chrono::steady_clock::now();
    std::cout<<name<<" ns/control="<<std::chrono::duration<double,std::nano>(end-start).count()/(rounds*images.size())<<" sum="<<sum<<'\n';
}
int main(int argc,char**){
    snd::Voice a,b;uint64_t words=0,samples=0;snd::Image p{};
    for(unsigned v=0;v<256;++v){p.fill(uint8_t(v));verify(p,a,b,words,samples);}
    for(unsigned i=0;i<768;++i){p.fill(0);p[i]=255;verify(p,a,b,words,samples);}
    for(unsigned k=0;k<128;++k){for(auto& v:p)v=uint8_t(next());verify(p,a,b,words,samples);}
    cluster::spatial::ReactionField field;std::vector<snd::Image> images;
    for(unsigned k=0;k<128;++k){require(field.advance(),"field advance");verify(field.pixels(),a,b,words,samples);images.push_back(field.pixels());}
    std::cout<<"PASS words="<<words<<" PCM_samples="<<samples<<" digest="<<digest<<" voice_bytes="<<sizeof(a)<<'\n';
    if(argc>1)for(unsigned r=0;r<3;++r){if(r%2==0){bench(reference,images,"base");bench(snd::controls,images,"overlay");}else{bench(snd::controls,images,"overlay");bench(reference,images,"base");}}
}
