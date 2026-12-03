#include <array>
#include <atomic>
#include <cstdint>
#include <algorithm>
#include <iostream>
#include <string>
#include <cstdlib>
using DWORD=uint32_t; using LPSTR=char*;using HWAVEOUT=void*;
struct WAVEFORMATEX{unsigned wFormatTag,nChannels,nSamplesPerSec,wBitsPerSample,nBlockAlign,nAvgBytesPerSec;};
struct WAVEHDR{LPSTR lpData;DWORD dwBufferLength,dwFlags;};
constexpr unsigned WAVE_FORMAT_PCM=1,WAVE_MAPPER=0,CALLBACK_NULL=0,MMSYSERR_NOERROR=0,WHDR_INQUEUE=16;
static std::atomic<uint32_t> word{1},stamp{100},epoch{0};
static std::atomic<bool> stop{false},ok{false};
static std::string mode; static unsigned opens=0,prepares=0,writes=0,resets=0,unprepares=0,closes=0;
static std::array<WAVEHDR*,4> retained{};
static void require(bool v,const char* why){if(!v){std::cerr<<why<<'\n';std::abort();}}
static unsigned waveOutOpen(HWAVEOUT* d,unsigned,WAVEFORMATEX*,unsigned,unsigned,unsigned){++opens;*d=&retained;prepares=0;return mode=="open"?1:0;}
static unsigned waveOutPrepareHeader(HWAVEOUT,WAVEHDR* h,std::size_t){if(mode=="prepare"&&prepares==2)return 1;retained.at(prepares++)=h;return 0;}
static unsigned waveOutWrite(HWAVEOUT,WAVEHDR* h,std::size_t){if(mode=="write")return 1;h->dwFlags|=WHDR_INQUEUE;if(++writes%4==0)stop=true;return 0;}
static unsigned waveOutReset(HWAVEOUT){++resets;if(mode=="reset")return 1;for(unsigned i=0;i<prepares;++i)retained[i]->dwFlags&=~WHDR_INQUEUE;return 0;}
static unsigned waveOutUnprepareHeader(HWAVEOUT,WAVEHDR* h,std::size_t){++unprepares;return (mode=="unprepare"||(h->dwFlags&WHDR_INQUEUE))?33:0;}
static unsigned waveOutClose(HWAVEOUT){++closes;return mode=="close"||mode=="reset"||mode=="unprepare"?33:0;}
#include "desktop_waveout.hpp"
struct TestVoice{void render(uint32_t c,int16_t* p,unsigned n){std::fill_n(p,n,int16_t(c?123:0));}};
static uint32_t now(){return 100;}
static auto run(){return cluster::desktop::waveout_owner<TestVoice,24000>(word,stamp,epoch,stop,ok,now);}
int main(int argc,char**argv){require(argc==2||argc==3,"mode");mode=argv[1];const auto result=run();require(opens==1&&!ok,"owner inactive");
 if(mode=="open")require(prepares==0&&closes==0,"open rejected");
 else {require(resets==1&&closes==1&&unprepares==prepares,"cleanup attempted");if(mode=="prepare")require(prepares==2&&writes==0,"partial prepare");else if(mode=="write")require(writes==0,"write rejected");else require(writes==4,"four buffers");}
 bool fault=mode=="reset"||mode=="unprepare"||mode=="close";
 if(fault)for(auto* h:retained){require(h->dwBufferLength==512,"retained header");volatile char s=h->lpData[0];(void)s;}
 using namespace cluster::desktop;
 const int expected=fault?4:mode=="open"?2:(mode=="prepare"||mode=="write")?3:0;
 require(audio_exit_status(false,0,result)==expected,"normal GUI exit");
 require(audio_exit_status(false,-1,result)==(fault?4:1),"GUI failure precedence");
 require(audio_exit_status(true,0,result)==0&&audio_exit_status(true,-1,result)==1,"smoke precedence");
 require(audio_exit_status(false,0,AudioResult::not_started)==3,"not started");
 stop=false;mode="normal";const auto second=run();require(opens==(fault?1:2),"reentry only if released");
 require(second==(fault?AudioResult::cleanup_failed:AudioResult::clean),"second disposition");
 if(argc==3)return audio_exit_status(false,0,result);
 std::cout<<argv[1]<<" PASS\n";
}
