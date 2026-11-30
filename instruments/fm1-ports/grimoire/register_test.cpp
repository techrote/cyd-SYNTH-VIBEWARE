#include "panel.hpp"
#include <cassert>
#include <iostream>
#include <set>
#include <cmath>
#include <string>
#include <filesystem>
#include <fstream>
using namespace grimoire;
static void tap(Touch& t,int x,int y){t.down(x,y);t.up();}
static void quiet(Engine& e){for(int i=0;i<128;++i)assert(e.sample()==0);}
static std::uint32_t held(Engine& e,int x,int y) {
    e.down({x,y});for(int i=0;i<4096;++i){if(i%128==0)e.move({x,y});e.sample();}
    const auto before=e.snapshot().phase[0];e.sample();return e.snapshot().phase[0]-before;
}
static void le(std::ostream& o,unsigned v,int n){while(n--){o.put(char(v&255));v>>=8;}}
static void media(const std::filesystem::path& path,int material,bool low){
    Engine e;Touch t(e);tap(t,material*64+20,12);if(low)tap(t,material*64+20,12);
    assert(e.snapshot().reference==low);tap(t,200,12);
    std::ofstream o(path,std::ios::binary);constexpr unsigned count=3*rate;
    o.write("RIFF",4);le(o,36+count*2,4);o.write("WAVEfmt ",8);le(o,16,4);le(o,1,2);le(o,1,2);
    le(o,rate,4);le(o,rate*2,4);le(o,2,2);le(o,16,2);o.write("data",4);le(o,count*2,4);
    unsigned nonzero=0;int peak=0;
    for(int i=0;i<int(count);++i){
        if(i==rate)t.down(20,70);
        if(i>=rate&&i<2*rate&&i%120==0)t.move(20+(i-rate)*280/rate,70+(i-rate)*110/rate);
        if(i==2*rate)t.up();
        if(i==rate*11/4)tap(t,300,12);
        const auto v=e.sample();nonzero+=v!=0;peak=std::max(peak,std::abs(int(v)));le(o,std::uint16_t(v),2);
        if(i>=rate*11/4)assert(v==0);
    }
    assert(o.good()&&nonzero>rate&&peak>1000&&peak<=8192);
}
int main(int argc,char** argv){
    assert(argc<=2);
    Engine e;Touch t(e);assert(!e.snapshot().reference);
    assert(t.down(20,12));t.down(20,12);t.up();assert(!e.snapshot().reference);
    assert(t.down(20,12));t.up();assert(e.snapshot().reference&&e.snapshot().muted);quiet(e);
    tap(t,90,12);assert(e.snapshot().reference&&e.snapshot().material==1);quiet(e);
    tap(t,200,12);assert(e.snapshot().auto_on);for(int i=0;i<1000;++i)e.sample();
    tap(t,90,12);assert(e.snapshot().reference&&!e.snapshot().auto_on);quiet(e);
    assert(t.cancel());tap(t,90,12);assert(e.snapshot().reference);tap(t,90,12);assert(!e.snapshot().reference);quiet(e);
    // A normal performance gesture and a different material break the pair.
    tap(t,20,12);t.down(160,120);t.up();tap(t,20,12);assert(!e.snapshot().reference);
    tap(t,90,12);tap(t,20,12);assert(!e.snapshot().reference);
    tap(t,20,12);assert(e.snapshot().reference);quiet(e);
    std::uint64_t samples=0,pixels=0;double first=0,last=0;
    for(int m=0;m<3;++m){
        std::set<std::uint32_t> notes;std::uint32_t previous=0;
        for(int x=0;x<128;++x){
            Engine low,high;low.material(m);high.material(m);low.toggle_register();
            const auto a=held(low,x,64),b=held(high,x,64);samples+=8194;
            assert(a>=previous&&a==increment(x,true)&&b==increment(x));previous=a;notes.insert(a);
            assert(std::abs(double(a)/b-0.5946035575)<0.000001);
            std::array<std::int16_t,128> p{},q{};low.process(p.data(),p.size());high.process(q.data(),q.size());
            assert(p!=q);for(auto v:p)assert(v>=-8192&&v<=8192);samples+=256;
            low.up();for(int j=0;j<1366;++j)low.sample();assert(low.snapshot().envelope==0);
            low.panic();quiet(low);
            if(x==0)first=double(a)*rate/4294967296.0;
            if(x==127)last=double(a)*rate/4294967296.0;
        }
        assert(notes.size()==24);
        Engine mode;mode.material(m);mode.toggle_register();held(mode,63,90);
        const auto s=mode.snapshot();std::array<std::uint16_t,width> rowbuf{};std::array<std::uint16_t,width*8> strip{};
        for(int y=0;y<height;y+=8){assert(render_strip(s,y,8,strip.data()));for(int j=0;j<8;++j){row(s,y+j,rowbuf.data());for(int x=0;x<width;++x){assert(rowbuf[x]==strip[j*width+x]);++pixels;}}}
        row(s,0,rowbuf.data());assert(rowbuf[m*64]==0x03ff);
    }
    // Board-session command/flush and coherent frame-local labels across switch.
    BoardSession session;PanelRaster raster;PanelWork work;session.arm();session.poll(true,false,0,0,1);
    auto boardtap=[&](int x,int y,unsigned now){const bool flush=session.poll(true,true,x,y,now);session.poll(true,false,0,0,now+1);return flush;};
    assert(boardtap(20,12,2));assert(boardtap(20,12,4));assert(session.frame().engine.reference);
    std::array<std::int16_t,128> out{};session.audio(6,out.data(),out.size());for(auto v:out)assert(v==0);
    int label=0;for(unsigned now=50;now<122;++now){
        if(now==60){assert(boardtap(20,12,now));assert(boardtap(20,12,now+2));assert(!session.frame().engine.reference);}
        assert(work.step(now,session,raster,[](int,int){return true;},[&](int,int,const char* text){if(label==0)assert(std::string(text)=="Amber Lo");++label;}));
    }assert(label==12);
    if(argc==2){
        const std::filesystem::path dir=argv[1];std::filesystem::create_directories(dir);
        const char* names[]={"amber","iron","abyss"};
        for(int m=0;m<3;++m)for(bool low:{false,true})media(dir/(std::string("register-")+names[m]+(low?"-C2.wav":"-A2.wav")),m,low);
    }
    std::cout<<"PASS register: "<<samples<<" held/continuation PCM samples, "<<pixels<<" exact RGB565 pixels, 24 notes/material, "<<first<<".."<<last<<" Hz; flush, panic and coherent labels; engine="<<sizeof(Engine)<<" touch="<<sizeof(Touch)<<" session="<<sizeof(BoardSession)<<'\n';
}
