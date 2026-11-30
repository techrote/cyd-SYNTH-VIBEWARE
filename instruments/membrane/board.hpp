#pragma once
#include "core.hpp"
namespace membrane {
// Source-only digital target service. No GPIO audio/ISR/driver ownership.
class Board {
 Engine engine_; Panel panel_;
 uint64_t lastPoll_=0,lastClock_=0,due_=0,frameAt_=0;
 unsigned frac_=0,label_=7;int scan_=height;
 bool polled_=false,clock_=false,contact_=false;
 void cancel(){engine_.panic();contact_=false;}
 void expire(uint64_t now){if(contact_&&(now<lastPoll_||now-lastPoll_>60000))cancel();}
public:
 void poll(bool valid,bool down,int x,int y,uint64_t now){
  expire(now);
  if(!valid||(polled_&&now<lastPoll_)||(down&&(x<0||x>=width||y<0||y>=height))){cancel();return;}
  lastPoll_=now;polled_=true;engine_.touch(true,down,x,y);contact_=engine_.snapshot().contact;
 }
 bool digital(uint64_t now,int16_t* out){
  if(!out)return false;
  expire(now);
  if(!clock_||now<lastClock_){if(clock_)cancel();clock_=true;due_=now;frac_=0;}
  lastClock_=now;if(now<due_)return false;
  if(now-due_>10667){cancel();due_=now;frac_=0;}
  engine_.render(out,128);due_+=5333;if(++frac_==3){++due_;frac_=0;}return true;
 }
 void panic(){cancel();}
 Snapshot snapshot()const{return engine_.snapshot();}
 template<class Capture,class Strip,class Label>
 bool present(uint64_t now,Capture capture,Strip strip,Label label){
  // Snapshot, one 4-row transfer, or one label per invocation, never a whole frame.
  if(scan_==height&&label_==7){if(now<frameAt_||now-frameAt_<66667)return true;panel_.capture(engine_.snapshot());capture();frameAt_=now;scan_=0;label_=0;return true;}
  if(scan_<height){if(!strip(panel_,scan_,4))return false;scan_+=4;return true;}
  if(label_<7){label(label_);++label_;}return true;
 }
};
}
