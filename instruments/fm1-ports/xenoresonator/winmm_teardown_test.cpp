// Host fault injection of the extracted production audio() body. Not a real endpoint.
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
using LPSTR=char*; using HWAVEOUT=void*;
struct WAVEFORMATEX {unsigned wFormatTag,nChannels,nSamplesPerSec,wBitsPerSample,nBlockAlign,nAvgBytesPerSec;};
struct WAVEHDR {LPSTR lpData; unsigned dwBufferLength,dwFlags;};
constexpr unsigned WAVE_FORMAT_PCM=1,WAVE_MAPPER=0,CALLBACK_NULL=0,MMSYSERR_NOERROR=0,WHDR_INQUEUE=1,rate=24000;
static std::atomic<bool> closing{false},failed{false};
static bool smoke=false;
static WAVEHDR* retained[3]{};
static unsigned prepares=0,writes=0,opens=0,resets=0,unprepares=0,closes=0;
static int scenario=0;
unsigned waveOutOpen(HWAVEOUT* p,unsigned,WAVEFORMATEX*,int,int,unsigned){++opens;if(scenario==4)return 1;*p=(void*)1;return 0;}
unsigned waveOutPrepareHeader(HWAVEOUT,WAVEHDR* h,unsigned){const auto i=prepares++;if(scenario==5&&i==1)return 1;retained[i]=h;return 0;}
unsigned waveOutWrite(HWAVEOUT,WAVEHDR* h,unsigned){++writes;if(scenario==6&&writes==2)return 1;h->dwFlags|=WHDR_INQUEUE;if(writes==3)closing=true;return 0;}
unsigned waveOutReset(HWAVEOUT){++resets;if(scenario==1)return 1;for(auto h:retained)if(h)h->dwFlags=0;return 0;}
unsigned waveOutUnprepareHeader(HWAVEOUT,WAVEHDR* h,unsigned){++unprepares;if(scenario==2||(h->dwFlags&WHDR_INQUEUE))return 1;for(auto& p:retained)if(p==h)p=nullptr;return 0;}
unsigned waveOutClose(HWAVEOUT){++closes;for(auto h:retained)if(h)return 1;return scenario==3?1:0;}
static void Sleep(int){}
struct Engine {void render(int16_t* b,unsigned n){for(unsigned i=0;i<n;++i)b[i]=123;} int view(){return 0;}};
struct Bus {void pump(Engine&,uint32_t&,uint32_t&){} void publish(int){} };static Bus bus;
enum class DesktopResult {failed,idle,work};
struct DesktopAudio {template<class B>DesktopResult step(Bus&,Engine& e,int16_t(&pcm)[3][128],B& b,unsigned n){for(unsigned i=0;i<n;++i)if(b.available(i)){e.render(pcm[i],128);if(!b.write(i))return DesktopResult::failed;}return DesktopResult::work;}};
#include "selected.inc"
int main(int argc,char** argv){assert(argc==2);scenario=std::atoi(argv[1]);assert(scenario>=0&&scenario<=6);audio();assert(opens==1);assert(failed==(scenario!=0));
 if(scenario==4){assert(!prepares&&!writes&&!resets&&!unprepares&&!closes);}
 else if(scenario==5){assert(prepares==2&&writes==0&&resets==1&&unprepares==1&&closes==1);}
 else{assert(prepares==3&&writes==(scenario==6?2u:3u)&&resets==1&&unprepares==3&&closes==1);}
 if(scenario==1||scenario==2){for(auto h:retained){assert(h);volatile unsigned size=h->dwBufferLength;volatile int16_t sample=*reinterpret_cast<int16_t*>(h->lpData);assert(size==256&&sample==123);}}
 else{for(auto h:retained)assert(!h);}
 const auto w=writes,p=prepares,r=resets,u=unprepares,c=closes;audio();assert(failed&&opens==1&&writes==w&&prepares==p&&resets==r&&unprepares==u&&closes==c);
 std::printf("PASS scenario=%d opens=%u writes=%u\n",scenario,opens,writes);
}
