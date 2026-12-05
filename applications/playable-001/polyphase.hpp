#pragma once
#include "instruments/phasespace/core.hpp"
#include "performance.hpp"
#include <array>
#include <cstdint>
#include <algorithm>

// Actual PHASESPACE kernel per voice, with a fixed-size note scheduler. The
// donor's 18-note C Dorian table supplies pitch; no substitute oscillator.
namespace polyphase {
constexpr unsigned notes=18, capacity=8;
constexpr uint32_t note_mask=(1u<<notes)-1u;
struct Settings {
 unsigned patch=0, chord=0, tone=55, arp=0, bpm=120;
 bool valid() const{return patch<6&&chord<4&&tone<=100&&arp<4&&bpm>=60&&bpm<=240;}
};
struct Voice {
 phase::Engine engine;
 unsigned note=notes, tail=0, seq=0;
 bool gate=false;
};
class Instrument {
 std::array<Voice,capacity> voices{};
 std::array<uint64_t,notes> stamps{};
 uint64_t order=0;
 uint32_t keys=0, suppressed=0, touch_notes=0, latched=0;
 unsigned root=notes;
 bool hold=false;unsigned bottom=0;
 uint32_t arp_source=0,arp_samples=0;uint64_t arp_steps=0;
 uint32_t desired()const{return ((keys&~suppressed)|touch_notes|latched)&note_mask;}
 void refresh(uint32_t before){const auto added=desired()&~before;for(unsigned n=0;n<notes;++n)if(added&(1u<<n))stamps[n]=++order;}
 static uint32_t chord(unsigned n,unsigned mode){
  if(n>=notes)return 0;
  uint32_t m=1u<<n;
  if(mode==1||mode==2){if(n+2<notes)m|=1u<<(n+2);if(n+4<notes)m|=1u<<(n+4);if(mode==2&&n+6<notes)m|=1u<<(n+6);}
  if(mode==3&&n+7<notes)m|=1u<<(n+7);
  return m;
 }
 uint32_t chosen()const{
  uint32_t available=desired(),out=0;
  for(unsigned k=0;k<capacity&&available;++k){unsigned best=notes;for(unsigned n=0;n<notes;++n)if((available&(1u<<n))&&(best==notes||stamps[n]>stamps[best]))best=n;
   out|=1u<<best;available&=~(1u<<best);}
  return out;
 }
 void reset_arp(){arp_source=0;arp_samples=0;arp_steps=0;}
 uint32_t arpeggiated(uint32_t source){
  if(!settings.arp){reset_arp();return source;}
  if(source!=arp_source){arp_source=source;arp_samples=0;arp_steps=0;}
  if(!source)return 0;
  std::array<unsigned,capacity> pitch{};unsigned count=0;for(unsigned n=0;n<notes&&count<capacity;++n)if(source&(1u<<n))pitch[count++]=n;
  const unsigned period=settings.arp==3&&count>1?2*count-2:count;unsigned k=unsigned(arp_steps%period);
  unsigned index=settings.arp==1?k:settings.arp==2?count-1-k:(k<count?k:period-k);
  const unsigned step=phase::rate*15u/settings.bpm;
  return arp_samples<step*3u/4u?1u<<pitch[index]:0u;
 }
 void advance_arp(){if(!settings.arp)return;const unsigned step=phase::rate*15u/settings.bpm;arp_samples+=phase::block;while(arp_samples>=step){arp_samples-=step;++arp_steps;}}
 phase::Control control(Voice& v,bool panic=false)const{
  phase::Control c;c.quant=true;c.x=(v.note*320u+17u)/18u;c.y=207u-settings.tone*207u/100u;
  c.preset=settings.patch;c.gate=v.gate;c.panic=panic;c.seq=++v.seq;return c;
 }
public:
 Settings settings{};
 unsigned active_count()const{unsigned n=0;for(const auto& v:voices)n+=unsigned(v.note<notes);return n;}
 uint32_t gates()const{uint32_t m=0;for(const auto& v:voices)if(v.note<notes&&v.gate)m|=1u<<v.note;return m;}
 uint32_t requested()const{return desired();}
 bool sustain()const{return hold;}
 bool set(Settings s){if(!s.valid())return false;const bool reset=s.arp!=settings.arp||s.bpm!=settings.bpm;settings=s;if(reset)reset_arp();return true;}
 // Suppress held physical keys after panic/selection until their own release.
 // This remains live even if another instrument is selected.
 bool key(unsigned n,bool down,bool enabled){
  if(n>=notes)return false;
  const uint32_t bit=1u<<n,before=desired();
  if(down){if(keys&bit)return false;keys|=bit;if(!enabled)suppressed|=bit;}
  else {if(hold&&(keys&bit)&&!(suppressed&bit)&&enabled)latched|=bit;keys&=~bit;suppressed&=~bit;}
  refresh(before);return down&&enabled;
 }
 void sustain_toggle(){hold=!hold;if(!hold)latched=0;}
 void release_touch(){if(hold)latched|=touch_notes;touch_notes=0;root=notes;}
 void play(unsigned n){if(n>=notes||n==root)return;const auto before=desired();if(hold)latched|=touch_notes;root=n;touch_notes=chord(n,settings.chord);refresh(before);}
 void panic(){
  suppressed|=keys;touch_notes=latched=0;root=notes;hold=false;bottom=0;reset_arp();
  for(auto& v:voices)if(v.note<notes){v.gate=false;int16_t sample=0;v.engine.render(control(v,true).pack(),&sample,1);v.note=notes;v.tail=0;}
 }
 void render(int16_t* pcm){
  const auto source=chosen(),want=arpeggiated(source);uint32_t assigned=0;
  for(auto& v:voices)if(v.note<notes){
   const auto bit=1u<<v.note;assigned|=bit;
   if(want&bit){v.gate=true;v.tail=3;}
   else if(v.gate){v.gate=false;v.tail=3;}
  }
  for(unsigned n=0;n<notes;++n)if((want&(1u<<n))&&!(assigned&(1u<<n))){
   for(auto& v:voices)if(v.note==notes){v.note=n;v.gate=true;v.tail=3;break;}
  }
  std::array<int32_t,phase::block> accum{};
  std::array<int16_t,phase::block> mono{};
  for(auto& v:voices)if(v.note<notes){
   v.engine.render(control(v).pack(),mono.data(),mono.size());
   for(unsigned i=0;i<phase::block;++i)accum[i]+=mono[i];
   if(!v.gate&&v.tail&&!--v.tail)v.note=notes;
  }
  // Donor hard limit +/-7800 per voice. Fixed /3 headroom <=20800;
  // do not change level based on allocation, which would cause pumping.
  for(unsigned i=0;i<phase::block;++i)pcm[i]=int16_t(accum[i]/3);
  advance_arp();
 }
 void contact(bool down,unsigned x,unsigned y,bool first){
  if(!down){bottom=0;release_touch();return;}
  // A performance-strip contact owns ARP or RATE until release. Crossing
  // vertically into TONE/notes must never retarget that held touch. RATE
  // updates only while the pointer remains in its strip; outside freezes.
  if(bottom){
   if(bottom==2&&y>=204){Settings next=settings;next.bpm=60u+unsigned(x-150)*180u/169u;set(next);}
   return;
  }
  if(first&&y<32){settings.patch=std::min(5u,x*6u/320u);return;}
  if(first&&y<64&&y>=32){unsigned k=x/64;if(k<4)settings.chord=k;else sustain_toggle();return;}
  if(y>=64&&y<96&&(first||root==notes)){settings.tone=x*100u/319u;return;}
  if(y>=96&&y<204){unsigned n=x*9u/320u+(y<150?9u:0u);if(first||root<notes)play(n);return;}
  if(y>=204){if(root<notes)release_touch();if(first)bottom=x<150?1u:2u;Settings next=settings;if(bottom==1){if(first){next.arp=(next.arp+1)%4;set(next);}}else if(bottom==2){next.bpm=60u+unsigned(x-150)*180u/169u;set(next);}return;}
  if(root<notes)release_touch();
 }
 void row(unsigned y,uint16_t* dst)const{
  using performance::label;
  std::fill_n(dst,320,uint16_t(0x0862));
  if(y<32){static constexpr const char* names[]={"GLASS","METAL","SOFT","DETUNE","LOCK","FLUX"};for(unsigned i=0;i<6;++i){unsigned a=i*320/6,b=(i+1)*320/6;std::fill(dst+a+1,dst+b,uint16_t(i==settings.patch?0x39eb:0x18c5));label(dst,y,a+4,11,names[i],i==settings.patch?0xffff:0xce59);}return;}
  if(y<64){static constexpr const char* names[]={"NOTE","TRIAD","SEVENTH","OCTAVE","HOLD"};for(unsigned i=0;i<5;++i){unsigned a=i*64;bool on=i<4?i==settings.chord:hold;std::fill(dst+a+1,dst+a+64,uint16_t(on?0x3aab:0x18c5));label(dst,y,a+6,43,names[i],on?0xffff:0xce59);}return;}
  if(y<96){label(dst,y,10,67,"TONE",0xffff);performance::value(dst,y,280,67,settings.tone,0xffff);if(y>=80&&y<92){std::fill(dst+10,dst+310,uint16_t(0x2945));std::fill(dst+10,dst+10+3*settings.tone,uint16_t(0x67df));}return;}
  if(y<204){static constexpr const char* pitches[]={"C3","D3","EB3","F3","G3","A3","BB3","C4","D4","EB4","F4","G4","A4","BB4","C5","D5","EB5","F5"};static constexpr const char* hints[]={"A","S","D","F","G","H","J","K","L","Q","W","E","R","T","Y","U","I","O"};unsigned start=y<150?9u:0u,top=y<150?96u:150u;uint32_t sounding=gates(),requested_mask=desired();for(unsigned k=0;k<9;++k){unsigned n=start+k,a=(k*320+8)/9,b=((k+1)*320+8)/9;bool on=sounding&(1u<<n),pending=requested_mask&(1u<<n);if(y>top+2&&y<top+51)std::fill(dst+a+1,dst+b-1,uint16_t(on?0x3aab:pending?0x6144:n%7==0?0x29ac:0x18c5));label(dst,y,a+6,top+13,pitches[n],on?0xffff:0xce59);label(dst,y,a+12,top+32,hints[n],0x9cf3);}return;}
  static constexpr const char* arp_names[]={"ARP OFF","ARP UP","ARP DOWN","ARP BOUNCE"};
  if(y<222){std::fill(dst,dst+148,uint16_t(settings.arp?0x3aab:0x18c5));label(dst,y,8,209,arp_names[settings.arp],settings.arp?0xffff:0xce59);label(dst,y,160,209,"BPM",0xce59);performance::value(dst,y,188,209,settings.bpm,0xffff);}
  else {label(dst,y,8,226,"TAP ARP",0x9cf3);std::fill(dst+150,dst+310,uint16_t(0x2945));unsigned end=150+(settings.bpm-60)*160/180;std::fill(dst+150,dst+end,uint16_t(0x67df));label(dst,y,250,226,"RATE",0x9cf3);}
 }
};
}
