#include "../tts-articulation-003/core.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

static unsigned checks=0;
static void require(bool ok,const char* message){
    ++checks;
    if(!ok){std::fprintf(stderr,"FAIL %s\n",message);std::exit(1);}
}
template<class Engine>
static std::vector<int16_t> collect(Engine& e,size_t count,bool split){
    constexpr size_t parts[]={1,17,31,3,127,257,11};
    std::vector<int16_t> out(count);
    for(size_t at=0,i=0;at<count;++i){
        const size_t n=std::min(count-at,split?parts[i%7]:size_t(128));
        e.render(out.data()+at,n);at+=n;
    }
    return out;
}
static void configure(tts3::Spectral& e,bool free){
    if(free)e.free_scene();else require(e.import("AA EE OO SH MM",true),"phonetic scene");
    e.loop=true;e.start();
}
static void prepare_timeline(tts3::Panel& p){
    p.spectral=true;p.spec.free_scene();p.spec.loop=true;p.spec.start();
    p.begin_record();p.apply({0,0,0,1,5500},true);
    collect(p,128*3,false);p.apply({0,1,2,0,360},true);
    collect(p,128*7,false);p.apply({0,2,3,0,20},true);
    p.toggle_record();p.begin_replay();
}
int main(){
    for(bool free:{false,true}){
        tts3::Spectral a,b;configure(a,free);configure(b,free);
        const auto normal=collect(a,48000,false),split=collect(b,48000,true);
        require(normal==split,"spectral PCM independent of caller partition");
        require(std::any_of(normal.begin(),normal.end(),[](int16_t x){return x!=0;}),"digital activity");
        a.cancel();require(collect(a,513,true)==std::vector<int16_t>(513),"panic exact silence");
        a.start();b.start();require(collect(a,10031,true)==collect(b,10031,false),"restart deterministic");
        a.pause();const auto pos=a.pos,offset=a.offset;
        require(collect(a,987,true)==std::vector<int16_t>(987),"pause exact silence");
        require(a.pos==pos&&a.offset==offset,"pause preserves producer position");
        a.resume();require(collect(a,8000,true)==collect(b,8000,false),"resume partition invariant");
    }
    tts3::Panel a,b;prepare_timeline(a);prepare_timeline(b);
    require(collect(a,48000,false)==collect(b,48000,true),"gesture replay is sample-clocked");
    require(a.blockClock==b.blockClock,"producer clock counts samples, not calls");
    const auto clock=a.blockClock;a.render(nullptr,0);
    require(a.blockClock==clock,"empty render cannot advance timeline");
    const auto revision=a.spec.revision;
    a.apply({0,0,0,255,500},true);a.apply({0,0,255,0,500},true);
    require(a.spec.revision==revision,"malformed gesture rejected");
    a.cancel();a.touch(true,100,8);
    require(collect(a,513,true)==std::vector<int16_t>(513),"held input cannot restart panic");
    a.release();a.touch(true,100,8);a.release();
    const auto fresh=collect(a,4096,true);
    require(std::any_of(fresh.begin(),fresh.end(),[](int16_t x){return x!=0;}),"fresh gesture accepted");
    tts3::Panel stress;stress.spectral=true;stress.spec.free_scene();stress.spec.loop=true;stress.spec.start();
    std::array<int16_t,257> pcm{};
    for(unsigned i=0;i<12000;++i){
        stress.apply({0,uint8_t(i%32),uint8_t(i%5),uint8_t(i%3),uint16_t(i&1?65535:0)},false);
        stress.render(pcm.data(),1+i%pcm.size());
        for(auto x:pcm)require(std::abs(int(x))<=12000,"bounded spectral output");
        if(i%137==0){stress.cancel();stress.spec.start();}
    }
    std::printf("PASS %u speech renaissance checks; Spectral=%zu Panel=%zu bytes; cloud PCM only\n",checks,sizeof(tts3::Spectral),sizeof(tts3::Panel));
}
