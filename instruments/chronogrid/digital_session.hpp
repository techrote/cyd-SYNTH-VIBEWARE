#pragma once
#include "core.hpp"
namespace gridseq {
// Single-owner digital evaluator; no peripheral, queue or driver dependency.
struct DigitalSession {
 static constexpr uint32_t maxGapUs=32000;
 Surface surface; Engine engine;
 std::atomic<uint32_t> head{0};
 uint32_t lastUs=0,fraction=0;
 unsigned peak=0;
 bool armed=false,awaitRelease=true,fault=false;
 void begin(uint32_t now){lastUs=now;}
 void silence(){
  surface.cancel();++surface.c.seq;awaitRelease=true;peak=0;
  int16_t unused=0;engine.render(surface.c,&unused,0,&head);
 }
 void disarm(){if(armed){armed=false;silence();}}
 void latch(){if(fault)return;fault=true;armed=false;fraction=0;silence();}
 bool arm(){if(fault)return false;if(!armed){silence();armed=true;}return true;}
 void poll(bool down,int x,int y){
  if(fault||!armed)return;
  if(down&&(x<0||x>=int(width)||y<0||y>=int(height))){latch();return;}
  if(!down)awaitRelease=false;
  if(!awaitRelease)surface.touch(down,x,y);
  ++surface.c.seq;
  if(!surface.c.play){int16_t unused=0;engine.render(surface.c,&unused,0,&head);peak=0;}
 }
 unsigned service(uint32_t now){
  const uint32_t elapsed=now-lastUs;lastUs=now;
  if(fault)return 0;
  if(elapsed>maxGapUs){latch();return 0;}
  const uint32_t scaled=elapsed*rate+fraction;
  const unsigned frames=scaled/1000000u;fraction=scaled%1000000u;
  if(!frames)return 0;
  int16_t pcm[block];peak=0;
  for(unsigned left=frames;left;){
   const unsigned n=std::min(left,block);
   engine.render(surface.c,pcm,n,&head);
   for(unsigned i=0;i<n;++i){const int v=pcm[i];peak=std::max(peak,unsigned(v<0?-v:v));}
   left-=n;
  }
  return frames;
 }
};
}
