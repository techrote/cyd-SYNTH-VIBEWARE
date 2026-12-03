#include "spatial.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
namespace sf=cluster::spatial;
static void require(bool b,const char* what){if(!b){std::cerr<<"FAIL "<<what<<'\n';std::exit(1);}}
static void reference(const sf::Pixels& p,std::size_t y,uint16_t* out){
    if(y>=240||!out)return;
    for(std::size_t x=0;x<320;++x)out[x]=sf::color(p[(y/10)*sf::width+x/10]);
}
static uint64_t compared=0;
static void verify(const sf::Pixels& p){
    std::array<uint16_t,324> a{},b{}; a.fill(0xa55a);b=a;
    for(std::size_t y=0;y<242;++y){reference(p,y,a.data()+2);sf::row(p,y,b.data()+2);require(a==b,"row parity/guard");compared+=320;}
    sf::row(p,0,nullptr);sf::row(p,~std::size_t(0),b.data()+2);require(a==b,"invalid y");
}
#if defined(__GNUC__) || defined(__clang__)
#define NOINLINE __attribute__((noinline))
#else
#define NOINLINE __declspec(noinline)
#endif
NOINLINE static void old_row(const sf::Pixels& p,std::size_t y,uint16_t* out){reference(p,y,out);}
NOINLINE static void new_row(const sf::Pixels& p,std::size_t y,uint16_t* out){sf::row(p,y,out);}
using Fn=void(*)(const sf::Pixels&,std::size_t,uint16_t*);
NOINLINE static double bench(Fn f,const std::array<sf::Pixels,32>& frames,uint64_t& digest){
    std::array<uint16_t,320> buf{}; uint64_t sum=0;
    constexpr unsigned reps=180;
    const auto start=std::chrono::steady_clock::now();
    for(unsigned r=0;r<reps;++r)for(const auto& p:frames)for(unsigned y=0;y<240;++y){f(p,y,buf.data());sum+=buf[(y+r)%320];}
    auto ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count();
    digest=sum;return ns/(reps*frames.size()*240);
}
int main(int argc,char** argv){
    sf::Pixels p{};for(unsigned v=0;v<256;++v){p.fill(uint8_t(v));verify(p);}
    uint32_t seed=19;for(unsigned i=0;i<64;++i){for(auto& v:p)v=uint8_t(cluster::random(seed));verify(p);}
    sf::Field field;sf::ReactionField reaction;std::array<sf::Pixels,32> frames{};
    for(unsigned i=0;i<128;++i){require(field.advance()&&reaction.advance(),"advance");verify(field.pixels());verify(reaction.pixels());if(i%4==0)frames[i/4]=reaction.pixels();}
    std::cout<<"PASS "<<compared<<" pixel/guard comparisons (including invalid rows), all 256 intensities, 64 random images, 128 actual ticks per field\n";
    if(argc>1&&std::string(argv[1])=="bench"){
        for(unsigned i=0;i<3;++i){uint64_t a=0,b=0;double x=0,y=0;if(i%2==0){x=bench(old_row,frames,a);y=bench(new_row,frames,b);}else{y=bench(new_row,frames,b);x=bench(old_row,frames,a);}require(a==b,"benchmark checksum");std::cout<<"pair "<<i<<" ns/row old="<<x<<" new="<<y<<" ratio="<<x/y<<" checksum="<<a<<'\n';}
    }
}
