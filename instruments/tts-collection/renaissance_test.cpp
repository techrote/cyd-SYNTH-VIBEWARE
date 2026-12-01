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
    // The asymmetric limiter used to recreate DC after the input high-pass.
    // Measure an actual looping score after warmup, not an isolated filter.
    {
        tts3::Spectral dc;configure(dc,true);collect(dc,24000,true);
        const auto signal=collect(dc,96000,true);
        int64_t sum=0,energy=0;int peak=0;
        for(const auto x:signal){sum+=x;energy+=int64_t(x)*x;peak=std::max(peak,std::abs(int(x)));}
        const double mean=double(sum)/signal.size();
        std::printf("Spectral post-limiter DC mean=%.6f peak=%d rms=%.6f\n",mean,peak,std::sqrt(double(energy)/signal.size()));
        require(std::abs(mean)<8.,"post-limiter DC removed from actual looping score");
        require(energy>int64_t(signal.size())*10000&&peak<12000,"DC correction preserves activity and output headroom");
        dc.cancel();require(dc.outputMean==0&&collect(dc,513,true)==std::vector<int16_t>(513),"DC memory cleared by panic");
    }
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
    // Editing during a partial coefficient quantum must not depend on the
    // caller's fragment size; shortening the active cell may skip its tail.
    for(size_t prefix:{size_t(17),size_t(1001)}){
        tts3::Spectral edited,fragmented;configure(edited,true);configure(fragmented,true);
        require(collect(edited,prefix,false)==collect(fragmented,prefix,true),"edit prefix identity");
        for(auto* e:{&edited,&fragmented}){
            e->band=1;e->paint(0,5500,false);e->pitch(0,400);e->voicing(0,20);e->duration(0,20);
        }
        require(collect(edited,5001,false)==collect(fragmented,5001,true),"mid-quantum live edit partition");
        require(edited.pos==fragmented.pos&&edited.offset==fragmented.offset,"edited transport position");
    }
    // The visible panic region overrides held field contact in both instruments.
    for(bool spectral:{false,true}){
        tts3::Panel drag;drag.spectral=spectral;
        if(spectral){drag.spec.free_scene();drag.spec.loop=true;drag.spec.start();}
        else drag.eco.play(true);
        drag.touch(true,100,70);drag.touch(true,280,8);
        require(drag.blocked&&drag.eco.state==tts3::State::Cancelled&&drag.spec.state==tts3::State::Cancelled,"held drag reaches panic");
        require(collect(drag,513,true)==std::vector<int16_t>(513),"held drag panic silence");
        const auto stoppedEpoch=drag.epoch;
        drag.touch(true,280,8);drag.touch(true,100,8);
        require(drag.epoch==stoppedEpoch,"held panic neither resets repeatedly nor restarts");
        require(collect(drag,129,true)==std::vector<int16_t>(129),"held contact remains suppressed");
        drag.release();drag.touch(true,100,8);drag.release();
        const auto resumed=collect(drag,4096,true);
        require(std::any_of(resumed.begin(),resumed.end(),[](int16_t x){return x!=0;}),"fresh release recovers drag panic");
    }
    tts3::Panel stress;stress.spectral=true;stress.spec.free_scene();stress.spec.loop=true;stress.spec.start();
    std::array<int16_t,257> pcm{};
    for(unsigned i=0;i<12000;++i){
        stress.apply({0,uint8_t(i%32),uint8_t(i%5),uint8_t(i%3),uint16_t(i&1?65535:0)},false);
        const size_t count=1+i%pcm.size();pcm.fill(12345);
        stress.render(pcm.data(),count);
        require(std::isfinite(stress.spec.outputMean)&&std::abs(stress.spec.outputMean)<=12000.f,"bounded output DC estimator");
        for(size_t j=0;j<count;++j)require(std::abs(int(pcm[j]))<=12000,"bounded fresh spectral output");
        for(size_t j=count;j<pcm.size();++j)require(pcm[j]==12345,"partial render preserves suffix");
        if(i%137==0){stress.cancel();stress.spec.start();}
    }
    std::printf("PASS %u speech renaissance checks; Spectral=%zu Panel=%zu bytes; cloud PCM only\n",checks,sizeof(tts3::Spectral),sizeof(tts3::Panel));
}
