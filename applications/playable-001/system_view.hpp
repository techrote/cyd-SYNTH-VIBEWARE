#pragma once
#include "performance.hpp"
#include <algorithm>
#include <cstdint>
namespace systemview {
struct Runtime {
 unsigned queued=0,target=6,empty=0,resets=0,profile=1,recording=0,writer=0,frames=0;
 bool set(const uint32_t* a){if(a[1]>32||a[4]>2||a[5]>1||a[6]>1)return false;queued=std::min(a[0],32u);target=a[1];empty=a[2];resets=a[3];profile=a[4];recording=a[5];writer=a[6];frames=a[7];return true;}
};
inline void number(uint16_t* row,unsigned y,unsigned right,unsigned top,uint32_t n,uint16_t ink){
 char rev[10]{},text[11]{};unsigned len=0;
 do{rev[len++]=char('0'+n%10u);n/=10u;}while(n&&len<10);
 for(unsigned i=0;i<len;++i)text[i]=rev[len-1-i];
 const unsigned width=len*6u-1u,start=right>width?right-width:0u;
 performance::label(row,y,start,top,text,ink);
}
inline void pair(uint16_t* row,unsigned y,unsigned top,const char* left,uint32_t a,const char* right,uint32_t b){
 performance::label(row,y,8,top,left,0xce59);number(row,y,158,top,a,0xffff);performance::label(row,y,164,top,right,0xce59);number(row,y,318,top,b,0xffff);
}
inline void page(uint16_t* row,unsigned y,unsigned instrument,unsigned peak,unsigned generation,unsigned overflows,unsigned mode,
                 unsigned mix_mode,unsigned local,unsigned remote,unsigned drops,unsigned refused,const Runtime& rt){
 std::fill_n(row,320,uint16_t(0x0862));
 performance::label(row,y,12,33,"SYSTEM STATUS",0xffff,2);
 static constexpr const char* instruments[]={"PHASESPACE","CHRONOGRID","MEMBRANE","XENOBIO","SPECTRAL","POLYPHASE"};
 static constexpr const char* modes[]={"LOCAL","AUX","BLACKOUT"};
 static constexpr const char* mixes[]={"DRY","WIDE","ECHO","SPACE"};
 static constexpr const char* profiles[]={"LOW","BALANCED","SAFE"};
 performance::label(row,y,12,58,"INSTRUMENT",0xce59);performance::label(row,y,112,58,instruments[std::min(instrument,5u)],0xffff);
 performance::label(row,y,12,76,"MIX",0xce59);performance::label(row,y,54,76,mixes[std::min(mix_mode,3u)],0xffff);performance::label(row,y,166,76,"PEAK",0xce59);number(row,y,318,76,peak,0xffff);
 pair(row,y,94,"QUEUE",rt.queued,"TARGET",rt.target);
 performance::label(row,y,12,112,"PROFILE",0xce59);performance::label(row,y,88,112,profiles[std::min(rt.profile,2u)],0xffff);performance::label(row,y,166,112,"FRAMES",0xce59);number(row,y,318,112,rt.frames,0xffff);
 pair(row,y,130,"EMPTY",rt.empty,"RESETS",rt.resets);
 performance::label(row,y,12,148,"WORKER",0xce59);performance::label(row,y,88,148,modes[std::min(mode,2u)],0xffff);performance::label(row,y,166,148,"GEN",0xce59);number(row,y,318,148,generation,0xffff);
 pair(row,y,166,"LOCAL",local,"REMOTE",remote);
 pair(row,y,184,"DROPS",drops,"REFUSED",refused);
 performance::label(row,y,8,202,"EVENT OVR",0xce59);number(row,y,158,202,overflows,overflows?0xf986:0xffff);performance::label(row,y,166,202,"CAPTURE",0xce59);performance::label(row,y,238,202,rt.writer?"SAVING":rt.recording?"RECORD":"IDLE",rt.recording||rt.writer?0xf986:0xffff);
 if(y>=218){
  std::fill(row,row+159,uint16_t(0x2945));std::fill(row+161,row+320,uint16_t(rt.recording?0x7800:0x2945));
  performance::label(row,y,44,225,"LATENCY",0xffff);performance::label(row,y,204,225,rt.recording?"STOP REC":"RECORD",0xffff);
 }
}
}
