#include "field_av.hpp"
#include "reaction_sound.hpp"
#include <atomic>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <thread>
using DWORD=uint32_t;using LPSTR=char*;using HWAVEOUT=void*;
struct WAVEFORMATEX {unsigned wFormatTag,nChannels,nSamplesPerSec,wBitsPerSample,nBlockAlign,nAvgBytesPerSec;};
struct WAVEHDR {LPSTR lpData;DWORD dwBufferLength,dwFlags;};
constexpr unsigned WAVE_FORMAT_PCM=1,WAVE_MAPPER=0,CALLBACK_NULL=0,MMSYSERR_NOERROR=0,WHDR_INQUEUE=16;
namespace {
std::atomic<unsigned> writes{0},resets{0},nonzero{0},clock_ms{100},after_reset_writes{0};
std::atomic<bool> fail_reset{false},fail_write{false},fail_cleanup{false},fail_open{false},fail_prepare{false},fail_unprepare{false},fail_close{false};
std::array<WAVEHDR*,4> driver{};unsigned driver_prepared=0;
unsigned waveOutOpen(HWAVEOUT* d,unsigned,WAVEFORMATEX*,unsigned,unsigned,unsigned){if(fail_open)return 1;*d=&driver;return 0;}
unsigned waveOutPrepareHeader(HWAVEOUT,WAVEHDR* h,std::size_t){if(fail_prepare&&driver_prepared==2)return 1;driver[driver_prepared++]=h;return 0;}
unsigned waveOutWrite(HWAVEOUT,WAVEHDR* h,std::size_t){
    if(fail_write.load())return 1;
    const auto* p=reinterpret_cast<const int16_t*>(h->lpData);
    bool sound=false;for(unsigned i=0;i<h->dwBufferLength/sizeof(int16_t);++i)sound=sound||p[i]!=0;
    if(sound)++nonzero;
    if(resets.load())++after_reset_writes;
    h->dwFlags|=WHDR_INQUEUE;++writes;return 0;
}
unsigned waveOutReset(HWAVEOUT){
    const auto n=++resets;if(fail_cleanup.load()||(fail_reset.load()&&n==1))return 1;
    for(unsigned i=0;i<driver_prepared;++i)driver[i]->dwFlags&=~WHDR_INQUEUE;
    return 0;
}
unsigned waveOutUnprepareHeader(HWAVEOUT,WAVEHDR* h,std::size_t){return fail_unprepare||(h->dwFlags&WHDR_INQUEUE)?33:0;}
unsigned waveOutClose(HWAVEOUT){if(fail_close)return 33;for(unsigned i=0;i<driver_prepared;++i)if(driver[i]->dwFlags&WHDR_INQUEUE)return 33;return 0;}
}
#include "desktop_waveout.hpp"
namespace {
using namespace cluster;
std::atomic<uint32_t> audio_word{0},audio_stamp{0},audio_epoch{0};
std::atomic<bool> audio_stop{false},audio_ok{false};
uint32_t ms(){return clock_ms.load();}
void require(bool value,const char* msg){if(!value){std::cerr<<"FAIL: "<<msg<<'\n';std::abort();}}
template<class Predicate> bool wait_for(Predicate p){for(unsigned n=0;n<250;++n){if(p())return true;std::this_thread::sleep_for(std::chrono::milliseconds(2));}return p();}
void short_wait(){std::this_thread::sleep_for(std::chrono::milliseconds(40));}
void init(){writes=0;resets=0;nonzero=0;clock_ms=100;after_reset_writes=0;fail_reset=false;fail_write=false;fail_cleanup=false;fail_open=false;fail_prepare=false;fail_unprepare=false;fail_close=false;driver_prepared=0;audio_word=0x003f3f3fu;audio_stamp=100;audio_epoch=0;audio_stop=false;audio_ok=false;}
void panic(){desktop::emergency(audio_word,audio_epoch);}
template<class Voice,unsigned Rate> void exercise(const char* name){
    desktop::AudioResult result=desktop::AudioResult::not_started;
    auto launch=[&](){return std::thread([&]{result=desktop::waveout_owner<Voice,Rate>(audio_word,audio_stamp,audio_epoch,audio_stop,audio_ok,ms);});};
    auto full=[](){require(wait_for([]{return writes.load()==4;}),"four occupied buffers");require(nonzero==4,"all four nonzero");};
    auto finish=[](std::thread& t){audio_stop=true;t.join();};
    init();auto a=launch();full();panic();require(wait_for([]{return resets.load()==1;}),"in-service emergency reset");short_wait();require(writes==4&&audio_ok,"no post-panic silence queue");finish(a);require(result==desktop::AudioResult::clean,"normal exit status");require(resets==2,"teardown reset");
    init();auto b=launch();full();audio_word=0;short_wait();require(resets==0,"ordinary release does not flush");finish(b);
    init();auto c=launch();full();panic();audio_word=0x003f3f3fu;require(wait_for([]{return after_reset_writes.load()==4;}),"rapid rearm serviced only after reset");require(resets==1&&nonzero==8,"fresh nonzero buffers");finish(c);
    init();auto d=launch();full();clock_ms=221;require(wait_for([]{return resets.load()==1;}),"stale lease flush while full");short_wait();require(writes==4,"no stale writes");finish(d);
    init();auto e=launch();full();fail_reset=true;panic();require(wait_for([]{return resets.load()==2&&!audio_ok.load();}),"failed reset stops owner then teardown");require(writes==4,"no write after failed reset");finish(e);require(result==desktop::AudioResult::driver_failed,"in-service reset status");
    init();fail_write=true;auto f=launch();require(wait_for([]{return resets.load()==1;}),"failed write exits to teardown");require(writes==0&&!audio_ok,"no accepted write");finish(f);require(result==desktop::AudioResult::driver_failed,"write refusal status");
    // Last scenario: both resets fail, and the driver retains its buffers.
    // The owner must keep their storage valid after join and refuse reuse.
    init();auto g=launch();full();fail_cleanup=true;panic();
    require(wait_for([]{return resets.load()==2&&!audio_ok.load();}),"persistent reset failure exits");finish(g);require(result==desktop::AudioResult::cleanup_failed,"persistent cleanup status");
    require(writes==4,"no write after persistent reset failure");
    for(auto* h:driver){require(h->dwBufferLength==512&&(h->dwFlags&WHDR_INQUEUE),"retained queued header");
        volatile char sample=h->lpData[0];(void)sample;}
    driver_prepared=0;auto h=launch();h.join();require(result==desktop::AudioResult::cleanup_failed,"quarantine status");require(driver_prepared==0&&writes==4,"quarantine rejects reuse");
    std::cout<<name<<": 7/7 modeled driver scenarios PASS\n";
}
// Distinct Now specialization per fault keeps the quarantine test cases isolated.
template<class Voice,unsigned Rate,int Mode> int exit_case(){
    init();
    fail_open=Mode==2;fail_prepare=Mode==3;fail_cleanup=Mode==4;
    fail_unprepare=Mode==5;fail_close=Mode==6;
    audio_stop=true; // no playback: exercise final teardown independently of in-service reset
    auto now=[](){return ms();};
    auto result=desktop::waveout_owner<Voice,Rate>(audio_word,audio_stamp,audio_epoch,audio_stop,audio_ok,now);
    if(Mode>=4){
        require(driver_prepared==4,"all headers prepared before final fault");
        for(auto* h:driver){require(h->dwBufferLength==512,"retained header");volatile char sample=h->lpData[0];(void)sample;}
        driver_prepared=0;
        require(desktop::waveout_owner<Voice,Rate>(audio_word,audio_stamp,audio_epoch,audio_stop,audio_ok,now)==desktop::AudioResult::cleanup_failed&&driver_prepared==0,"final refusal quarantines slot");
    }
    return desktop::audio_exit_status(false,0,result);
}
template<class Voice,unsigned Rate> void status_cases(){
    require((exit_case<Voice,Rate,0>()==0),"normal exit");
    require((exit_case<Voice,Rate,2>()==2),"no endpoint exit");
    require((exit_case<Voice,Rate,3>()==3),"prepare refusal exit");
    require((exit_case<Voice,Rate,4>()==4),"final reset refusal exit");
    require((exit_case<Voice,Rate,5>()==4),"unprepare refusal exit");
    require((exit_case<Voice,Rate,6>()==4),"close refusal exit");
    require(desktop::audio_exit_status(true,0,desktop::AudioResult::not_started)==0,"smoke skips audio");
    require(desktop::audio_exit_status(true,-1,desktop::AudioResult::not_started)==1,"smoke GUI error");
    std::cout<<"8/8 exit disposition scenarios PASS\n";
}
}
int main(int argc,char** argv){
    if(argc==2){
        using V=cluster::av::Voice;constexpr auto rate=cluster::av::rate;
        if(std::strcmp(argv[1],"--exit-normal")==0)return exit_case<V,rate,0>();
        if(std::strcmp(argv[1],"--exit-open")==0)return exit_case<V,rate,2>();
        if(std::strcmp(argv[1],"--exit-prepare")==0)return exit_case<V,rate,3>();
        if(std::strcmp(argv[1],"--exit-reset")==0)return exit_case<V,rate,4>();
        if(std::strcmp(argv[1],"--exit-unprepare")==0)return exit_case<V,rate,5>();
        if(std::strcmp(argv[1],"--exit-close")==0)return exit_case<V,rate,6>();
        return 99;
    }
    if(argc!=1)return 99;
    status_cases<cluster::av::Voice,cluster::av::rate>();
    status_cases<cluster::spatial::sound::Voice,cluster::spatial::sound::rate>();
    exercise<cluster::av::Voice,cluster::av::rate>("VECTORFIELD");exercise<cluster::spatial::sound::Voice,cluster::spatial::sound::rate>("REACTION");
}
