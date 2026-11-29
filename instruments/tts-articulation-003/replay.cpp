#include "core.hpp"
#include "../tts-articulation/common/corpus.hpp"
#include "../tts-articulation/platform_consumer.hpp"
#include <clock_sink.hpp>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <vector>
#include <cstring>
using namespace tts3;
static void require(bool ok,const char* msg){if(!ok){std::fprintf(stderr,"FAIL %s\n",msg);std::exit(1);}}
static bool active(const std::vector<int16_t>& a){return std::any_of(a.begin(),a.end(),[](auto x){return x!=0;});}
static std::vector<int16_t> samples(Panel& p,unsigned blocks){std::vector<int16_t> a(size_t(blocks)*kBlock);for(unsigned i=0;i<blocks;++i)p.render(a.data()+i*kBlock,kBlock);return a;}
static void wav(const char* path,const std::vector<int16_t>& a){FILE* f=std::fopen(path,"wb");require(f!=nullptr,"wav open");uint8_t header[44]{};write_wav_header(header,uint32_t(a.size()));require(std::fwrite(header,1,44,f)==44,"header");require(std::fwrite(a.data(),2,a.size(),f)==a.size(),"pcm");require(std::fclose(f)==0,"wav close");}
static void ppm(const char* path,const Panel& p){FILE* f=std::fopen(path,"wb");require(f!=nullptr,"ppm open");std::fprintf(f,"P6\n320 240\n255\n");auto v=snapshot(p);uint16_t a[320]{};for(unsigned y=0;y<240;++y){row(v,y,a);for(auto x:a){std::fputc(((x>>11)&31)*255/31,f);std::fputc(((x>>5)&63)*255/63,f);std::fputc((x&31)*255/31,f);}}require(std::fclose(f)==0,"ppm close");}
int main(){
    auto start=std::chrono::steady_clock::now();
    Panel a,b;a.eco.reset(42);b.eco.reset(42);a.eco.play(true);b.eco.play(true);
    auto x=samples(a,2300),y=samples(b,2300);require(active(x)&&x==y,"seed replay");
    require(a.eco.events>20&&a.eco.mutated>0&&a.eco.heard>0,"churn");
    wav("xenolalia.wav",x);ppm("xenolalia.ppm",a);
    Panel c;c.eco.reset(42);c.eco.walls.fill(1);c.eco.play(true);auto negative=samples(c,2300);
    require(c.eco.heard==0&&c.eco.rejected>20&&x!=negative,"blocked convention negative");
    wav("xenolalia-isolated.wav",negative);
    std::printf("ecology events=%u heard=%u rejected=%u mutated=%u isolated-heard=%u isolated-rejected=%u\n",a.eco.events,a.eco.heard,a.eco.rejected,a.eco.mutated,c.eco.heard,c.eco.rejected);
    a.cancel();require(!active(samples(a,5)),"ecology panic");a.touch(true,100,10);require(!active(samples(a,3)),"held input rejected");a.release();a.touch(true,180,10);require(active(samples(a,30)),"fresh solo");a.release();samples(a,100);require(a.eco.state==State::Completed,"solo complete");
    Panel s;s.spectral=true;s.spec.start();auto baseline=samples(s,800);require(active(baseline)&&s.spec.state==State::Completed,"baseline completion");wav("spectral-baseline.wav",baseline);
    s.spec.save();s.spec.band=1;for(unsigned i=0;i<s.spec.requested.count;++i)s.spec.paint(i,700+35*i,false);
    require(s.spec.revision!=s.spec.appliedRevision,"pending gesture");s.spec.start();auto changed=samples(s,800);
    require(active(changed)&&changed!=baseline&&s.spec.revision==s.spec.appliedRevision,"applied gesture");wav("spectral-painted.wav",changed);ppm("spectral-mouth.ppm",s);
    s.spec.restore();s.spec.start();require(samples(s,800)==baseline,"undo exact");
    s.begin_record();s.spec.start();s.apply(Gesture{0,0,0,1,850},true);
    samples(s,10);s.apply(Gesture{0,1,2,0,310},true);s.toggle_record();
    const auto recorded=s.spec.requested;
    s.begin_replay();require(s.replaying&&s.spec.requested.cells[0].hz[1]!=850,"gesture base");
    samples(s,11);require(!s.replaying&&s.spec.requested.cells[0].hz[1]==recorded.cells[0].hz[1]&&s.spec.requested.cells[1].pitch==310,"timed replay");
    s.begin_replay();s.cancel();samples(s,20);require(!s.replaying&&!s.recording,"panic cancels timeline");
    s.begin_record();for(unsigned i=0;i<97;++i)s.apply(Gesture{0,0,2,0,140},true);
    require(s.gestureCount==96&&s.gestureFull&&!s.recording,"bounded gesture capacity");
    s.spec.free_scene();s.spec.record();s.spec.loop=true;s.spec.start();auto free=samples(s,800);require(active(free)&&s.spec.state==State::Looping,"free loop");wav("spectral-free.wav",free);
    s.spec.pause();require(!active(samples(s,3)),"pause silent");s.spec.resume();require(active(samples(s,3)),"resume");s.cancel();require(!active(samples(s,4)),"spectral panic");
    s.spec.loop=false;unsigned valid=0,truncated=0;std::vector<int16_t> corpus;
    for(const auto& item:kCommonFirstWaveCorpus){require(s.spec.import(item.payload,item.mode==CorpusMode::Phonemes),"corpus accepted");valid+=s.spec.outcome==ParseOutcome::Valid;truncated+=s.spec.outcome==ParseOutcome::Truncated;
        s.spec.start();while(s.spec.state==State::Playing){auto z=samples(s,1);corpus.insert(corpus.end(),z.begin(),z.end());require(corpus.size()<6000000,"bounded corpus");}}
    require(valid==13&&truncated==4,"corpus disposition");wav("spectral-corpus.wav",corpus);
    require(!s.spec.import("",false)&&s.spec.outcome==ParseOutcome::Empty,"empty refused");require(!active(samples(s,2)),"empty silent");
    require(!s.spec.import("NO_SUCH_PHONE",true),"bad phoneme");
    // Actual P26 digital producer, starvation witness and epoch recovery.
    cyd_platform::ClockSink sink;ClockedBlockProducer<cyd_platform::ClockSink> prod(sink);
    require(sink.tick()==sink.midpoint&&prod.arm(),"arm");a.release();a.eco.play(true);
    auto fill=[&](){return prod.fill([&](int16_t* p,size_t n){a.render(p,n);});};
    require(fill()&&fill(),"prime");unsigned nonneutral=0;for(unsigned i=0;i<2*kBlock;++i)nonneutral+=sink.tick()!=sink.midpoint;
    require(nonneutral>0,"real PCM to sink");require(sink.tick()==sink.midpoint&&sink.faulted()&&sink.starved(),"starvation latched");
    prod.service();require(!prod.armed()&&sink.tick()==sink.midpoint&&sink.acknowledged()&&sink.starved(),"epoch cleared sticky witness");
    // Mixed panel input, strip painting and generation under a single owner.
    a.release();for(unsigned i=0;i<2000;++i){if(i%101==0){a.cancel();a.release();a.toggle();a.release();a.touch(true,100,8);a.release();}
        a.touch(true,int(i%320),40+int(i%90));a.release();int16_t pcm[kBlock];a.render(pcm,kBlock);uint16_t line[320];row(snapshot(a),i%240,line);}
    auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    std::printf("corpus valid=%u truncated=%u; Panel=%zu Ecology=%zu Spectral=%zu View=%zu; combined host seconds=%.6f (not CYD timing)\n",valid,truncated,sizeof(Panel),sizeof(Ecology),sizeof(Spectral),sizeof(View),elapsed);
    return 0;
}
