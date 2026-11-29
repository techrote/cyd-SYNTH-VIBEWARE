#pragma once
#include "runtime.hpp"
namespace chronocyd {
// Single audio owner; poll even when all driver headers are occupied.
struct DesktopQueue {
 unsigned emergency=0,stop=0;
 bool failed=false;
 template<class Reset> bool sync(Runtime& r,Input& in,uint32_t now,Reset reset){
  if(failed)return false;
  r.pump(in,now);
  const auto e=in.emergencyEpoch.load(std::memory_order_acquire),s=r.stopEpoch;
  if(e==emergency&&s==stop)return true;
  emergency=e;stop=s;
  if(!reset())failed=true;
  return false; // discard prepared PCM; next pass must pump again
 }
 template<class Clock,class Reset,class Busy,class Fill,class Write>
 bool service(Runtime& r,Input& in,unsigned count,Clock now,Reset reset,Busy busy,Fill fill,Write write){
  if(!sync(r,in,now(),reset))return false;
  bool work=false;
  for(unsigned i=0;i<count;++i){
   if(!sync(r,in,now(),reset))break;
   if(busy(i))continue;
   fill(i);
   if(!sync(r,in,now(),reset))break;
   if(!write(i)){failed=true;reset();break;}
   work=true;
   if(!sync(r,in,now(),reset))break;
  }
  return work;
 }
};
}
