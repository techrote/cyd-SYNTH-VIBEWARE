#pragma once
#include <cstdint>
#include "runtime.hpp"
namespace chronocyd {
// Producer-side single-contact gate. BOOT must first be released for three polls.
struct TargetGate {
 bool armed=false,awaitRelease=true,buttonReady=false,contactActive=false;
 unsigned history=7;
 template<class Input> void poll(Input& in,bool button,bool down,int x,int y,uint32_t now,bool fault){
  history=((history<<1)|unsigned(button))&7u;
  if(fault){if(armed)in.emergency();armed=false;awaitRelease=true;contactActive=false;return;}
  if(history==0)buttonReady=true;
  if(history==7&&buttonReady){buttonReady=false;armed=!armed;awaitRelease=true;contactActive=false;in.emergency();return;}
  if(!armed)return;
  if(!down){
   // Only the release barrier or a real contact requires an UP event.
   // A rejected release must not permit a new DOWN before acknowledgement.
   if(!awaitRelease&&!contactActive)return;
   if(in.send(false,0,0,now)){awaitRelease=false;contactActive=false;}
   else awaitRelease=true;
   return;
  }
  if(awaitRelease)return;
  if(x<0||x>=320||y<0||y>=240||(x>=280&&y>=200)){in.emergency();awaitRelease=true;contactActive=false;return;}
  if(!in.send(true,x,y,now)){awaitRelease=true;contactActive=false;}else contactActive=true;
 }
};
// Classic ESP32 internal DAC consumes the upper byte of each 16-bit slot.
// Half-scale signed PCM, DC midpoint for silence; both slots identical.
inline uint16_t dacWord(int16_t sample){return uint16_t((32768+int32_t(sample)/2)&0xff00);}
// Digital-only board evaluator: one owner, no driver, no DMA audio queue.
// A service gap beyond 32 ms latches stop rather than catching up indefinitely.
struct DigitalSession {
 static constexpr uint32_t maxGapUs=32000;
 Input input;
 Runtime runtime;
 TargetGate gate;
 uint32_t lastUs=0,fraction=0;
 unsigned peak=0;
 bool fault=false;
 void begin(uint32_t nowUs){lastUs=nowUs;}
 void latch(uint32_t nowMs){
  fault=true;gate.poll(input,false,false,0,0,nowMs,true);
  input.emergency();runtime.pump(input,nowMs);fraction=0;peak=0;
 }
 void poll(bool boot,bool down,int x,int y,uint32_t nowMs){
  gate.poll(input,boot,down,x,y,nowMs,fault);
 }
 unsigned service(uint32_t nowUs,uint32_t nowMs){
  const uint32_t elapsed=nowUs-lastUs;lastUs=nowUs;
  if(fault)return 0;
  if(elapsed>maxGapUs){latch(nowMs);return 0;}
  const uint32_t scaled=elapsed*rate+fraction;
  unsigned frames=scaled/1000000u;fraction=scaled%1000000u;
  runtime.pump(input,nowMs);peak=0;
  int16_t pcm[128];
  for(unsigned left=frames;left;){
   const unsigned n=std::min(left,128u);runtime.engine.render(pcm,n);
   for(unsigned i=0;i<n;++i){const int v=pcm[i];peak=std::max(peak,unsigned(v<0?-v:v));}
   left-=n;
  }
  return frames;
 }
};
}
