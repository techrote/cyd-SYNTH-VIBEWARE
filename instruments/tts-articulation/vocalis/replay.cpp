#include "core.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace vocalis;
using namespace ttsart;

static void write_wav(const char* path,const std::vector<std::int16_t>& pcm){
    std::ofstream f(path,std::ios::binary);std::array<std::uint8_t,44> h{};
    write_wav_header(h.data(),std::uint32_t(pcm.size()));f.write(reinterpret_cast<char*>(h.data()),h.size());
    f.write(reinterpret_cast<const char*>(pcm.data()),std::streamsize(pcm.size()*sizeof(std::int16_t)));
}
static void write_ppm(const char* path,const Control& c,std::uint32_t snap){
    std::ofstream f(path,std::ios::binary);f<<"P6\n320 240\n255\n";
    std::array<std::uint16_t,kWidth> line{};
    for(unsigned y=0;y<kHeight;++y){row(c,snap,y,line.data());for(auto v:line){
        const unsigned char rgb[3]{(unsigned char)(((v>>11)&31)*255/31),(unsigned char)(((v>>5)&63)*255/63),(unsigned char)((v&31)*255/31)};
        f.write(reinterpret_cast<const char*>(rgb),3);
    }}
}
template<class Container>
static bool all_zero(const Container& v){return std::all_of(v.begin(),v.end(),[](auto x){return x==0;});}
static void require(bool ok,const char* what){if(!ok){std::cerr<<"VOCALIS FAIL: "<<what<<"\n";std::exit(2);}}

int main(int argc,char** argv){
    const char* text="hello cyber sand";
    for(int i=1;i+1<argc;++i)if(std::string(argv[i])=="--text")text=argv[i+1];
    const Phrase phrase=parse_text(text);require(phrase.count>2,"text parser produced too few phones");

    Surface s;s.c.panic=false;s.c.autoplay=true;s.c.gate=true;s.c.pitch_hz=145;s.c.effort=190;
    Engine e;
    std::vector<std::int16_t> pcm(kRate*3);
    auto t0=std::chrono::steady_clock::now();
    for(std::size_t p=0;p<pcm.size();p+=kBlock)e.render(s.c,phrase,pcm.data()+p,std::min<std::size_t>(kBlock,pcm.size()-p));
    auto t1=std::chrono::steady_clock::now();
    require(!all_zero(pcm),"phrase rendered silence");
    const auto peak=*std::max_element(pcm.begin(),pcm.end(),[](auto a,auto b){return std::abs(int(a))<std::abs(int(b));});
    require(std::abs(int(peak))<=12000,"output exceeded bounded peak");

    Engine a,b;std::vector<std::int16_t> pa(kRate),pb(kRate);
    for(std::size_t p=0;p<pa.size();p+=128)a.render(s.c,phrase,pa.data()+p,std::min<std::size_t>(128,pa.size()-p));
    const unsigned parts[]{17,31,64,127,5,89,211};unsigned pi=0;
    for(std::size_t p=0;p<pb.size();){auto n=std::min<std::size_t>(parts[pi++%7],pb.size()-p);b.render(s.c,phrase,pb.data()+p,n);p+=n;}
    require(pa==pb,"partition parity");

    Control panic=s.c;panic.panic=true;panic.autoplay=false;panic.gate=false;
    std::vector<std::int16_t> muted(511,123);e.render(panic,phrase,muted.data(),muted.size());require(all_zero(muted),"panic not immediately silent");

    const auto empty=parse_text_detailed("",true);
    require(empty.outcome==ParseOutcome::Empty&&empty.phrase.count==0,"empty text must not synthesize a vowel");

    Control auto_control=s.c;auto_control.panic=false;auto_control.autoplay=true;auto_control.gate=true;auto_control.phrase_loop=false;
    const auto phrase_a=parse_text("alpha voice");
    const auto phrase_b=parse_text("zoo wave");
    Engine replaced,fresh_phrase;
    std::array<std::int16_t,17> prefix{};replaced.render(auto_control,phrase_a,prefix.data(),prefix.size());
    std::array<std::int16_t,256> changed{},reference{};
    replaced.render(auto_control,phrase_b,changed.data(),changed.size());
    fresh_phrase.render(auto_control,phrase_b,reference.data(),reference.size());
    require(changed==reference,"phrase replacement must reset stale articulation state");

    Engine interrupted,fresh_restart;
    std::array<std::int16_t,19> dirty{};interrupted.render(auto_control,phrase_a,dirty.data(),dirty.size());
    Control inhibit=auto_control;inhibit.panic=true;std::array<std::int16_t,41> killed{};
    interrupted.render(inhibit,phrase_a,killed.data(),killed.size());require(all_zero(killed),"panic interruption silent");
    std::array<std::int16_t,256> restarted{},fresh_audio{};
    interrupted.render(auto_control,phrase_a,restarted.data(),restarted.size());
    fresh_restart.render(auto_control,phrase_a,fresh_audio.data(),fresh_audio.size());
    require(restarted==fresh_audio,"panic restart must begin from clean speech state");

    Surface g;
    g.touch(true,90,220);g.touch(false,0,0);
    g.touch(true,80,90);
    for(unsigned ms=20;ms<800;ms+=20){g.touch(true,24+int((ms*3)%260),20+int((ms/5)%130));g.tick(ms);}
    g.touch(false,0,0);
    g.touch(true,90,220);g.touch(false,0,0);
    require(g.gesture_count()>=2 && g.gesture_count()<=128,"gesture capture bounds");
    const auto before_x=g.c.x;
    g.touch(true,150,220);g.touch(false,0,0);
    for(unsigned ms=820;ms<1000;ms+=20)g.tick(ms);
    require(g.c.gesture_playback && g.c.x!=before_x,"gesture playback did not advance");

    write_wav("vocalis.wav",pcm);write_ppm("vocalis.ppm",s.c,e.snapshot());
    const auto us=std::chrono::duration_cast<std::chrono::microseconds>(t1-t0).count();
    std::cout<<"VOCALIS PASS tokens="<<unsigned(phrase.count)<<" samples="<<pcm.size()<<" render_us="<<us
             <<" x_realtime="<<(double(pcm.size())/double(kRate))/(double(us)/1e6)<<"\n";
    return 0;
}
