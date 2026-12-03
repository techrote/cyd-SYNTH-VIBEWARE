#include "runtime.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <string>
using namespace xenobio;
using DWORD=uint32_t; using LPSTR=char*; using HWAVEOUT=void*;
struct WAVEFORMATEX{unsigned wFormatTag,nChannels,nSamplesPerSec,wBitsPerSample,nBlockAlign,nAvgBytesPerSec;};
struct WAVEHDR{LPSTR lpData;DWORD dwBufferLength,dwFlags;};
constexpr unsigned WAVE_FORMAT_PCM=1,WAVE_MAPPER=0,CALLBACK_NULL=0,MMSYSERR_NOERROR=0,WHDR_INQUEUE=16;
static Runtime runtime;
static std::atomic<bool> stopping{false};
static std::atomic<int> audioStatus{0};
using Block=std::array<int16_t,128>;
static unsigned prepared=0,writes=0,resets=0,unprepares=0,closes=0,opens=0;
static std::array<WAVEHDR*,4> owned{};
static std::string mode;
static void require(bool v,const char* why){if(!v){std::cerr<<why<<'\n';std::abort();}}
static unsigned waveOutOpen(HWAVEOUT* d,unsigned,WAVEFORMATEX*,unsigned,unsigned,unsigned){++opens;*d=&owned;return mode=="open"?1:0;}
static unsigned waveOutPrepareHeader(HWAVEOUT,WAVEHDR* h,std::size_t){if(mode=="prepare"&&prepared==2)return 1; owned.at(prepared++)=h;return 0;}
static unsigned waveOutWrite(HWAVEOUT,WAVEHDR* h,std::size_t){if(mode=="write")return 1;h->dwFlags|=WHDR_INQUEUE;++writes;if(writes==4)stopping=true;return 0;}
static unsigned waveOutReset(HWAVEOUT){++resets;if(mode=="reset")return 1;for(unsigned i=0;i<prepared;++i)owned[i]->dwFlags&=~WHDR_INQUEUE;return 0;}
static unsigned waveOutUnprepareHeader(HWAVEOUT,WAVEHDR* h,std::size_t){++unprepares;return (mode=="unprepare"||(h->dwFlags&WHDR_INQUEUE))?33:0;}
static unsigned waveOutClose(HWAVEOUT){++closes;return mode=="close"||mode=="reset"||mode=="unprepare"?33:0;}
#include "audio_body.inc"
int main(int argc,char**argv){require(argc==2,"mode");mode=argv[1];std::thread t(audio);t.join();
 require(opens==1,"one open");
 if(mode=="open"){require(audioStatus==-1&&closes==0&&prepared==0,"open failure");}
 else {require(resets==1&&closes==1&&unprepares==prepared,"all cleanup attempted");
 if(mode=="normal")require(audioStatus==1&&writes==4,"normal");
 else require(audioStatus==-1,"fault visible");
 if(mode=="prepare")require(prepared==2&&writes==0,"partial prepare");
 else if(mode=="write")require(writes==0&&prepared==4,"write failure");
 else require(writes==4&&prepared==4,"four accepted writes");
 if(mode=="reset"||mode=="unprepare"||mode=="close")for(unsigned i=0;i<prepared;++i){auto* h=owned[i];require(h->dwBufferLength==sizeof(Block),"retained length");volatile auto s=h->lpData[0];(void)s;}
 }
 auto before=opens;std::thread retry(audio);retry.join();require(opens==before&&audioStatus==-1,"reentry rejected");
 std::cout<<mode<<" PASS\n";
}
