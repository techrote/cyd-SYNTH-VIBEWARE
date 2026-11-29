#include "digital_session.hpp"
#include <cstdlib>
#include <iostream>
using namespace gridseq;
static void check(bool v,const char* what){if(!v){std::cerr<<what<<'\n';std::exit(1);}}
int main(){
 DigitalSession s;s.begin(0xfffffff0u);
 check(s.service(84)==2&&s.fraction==400000,"clock rollover");
 check(!s.surface.c.play&&s.peak==0,"startup silent");
 check(s.arm(),"arm");s.poll(true,32,220);
 check(!s.surface.c.play,"held contact cannot start");
 s.poll(false,0,0);s.poll(true,32,220);
 check(s.surface.c.play,"fresh transport");s.poll(false,0,0);
 Engine ref;std::atomic<uint32_t> refHead{0};
 uint32_t now=84;unsigned total=0;bool audible=false;
 for(unsigned i=0;i<1000;++i){
  s.poll(false,0,0);now+=1001+i%17;
  const unsigned n=s.service(now);total+=n;
  int16_t pcm[block]{};ref.render(s.surface.c,pcm,n,&refHead);
  unsigned peak=0;for(unsigned j=0;j<n;++j){const int v=pcm[j];peak=std::max(peak,unsigned(v<0?-v:v));}
  check(s.peak==peak&&s.head==refHead.load()&&s.engine.events()==ref.events(),"matched reference");
  audible|=peak!=0;
 }
 check(audible&&total==24215,"real synthesis and cadence");
 s.poll(true,100,40);s.poll(true,280,220);
 check(!s.surface.c.play&&s.peak==0&&!(s.head.load()&(1u<<16)),"held panic");
 s.poll(true,32,220);check(!s.surface.c.play,"held panic barrier");
 s.poll(false,0,0);s.poll(true,32,220);check(s.surface.c.play,"panic recovery");
 s.disarm();check(!s.armed&&!s.surface.c.play&&s.peak==0,"disarm");
 check(s.arm(),"rearm");s.poll(true,32,220);check(!s.surface.c.play,"rearm barrier");
 s.poll(false,0,0);s.poll(true,32,220);check(s.surface.c.play,"rearm recovery");
 check(s.service(now+32000)==768,"bounded maximum");now+=32000;
 check(s.service(now+32001)==0&&s.fault&&!s.armed&&!s.surface.c.play&&s.peak==0,"stall latch");
 check(!s.arm()&&s.service(now+32002)==0,"no fault restart");
 const unsigned faultEpoch=s.surface.c.epoch;s.latch();check(s.surface.c.epoch==faultEpoch,"fault idempotence");
 DigitalSession invalid;invalid.begin(0);invalid.arm();invalid.poll(false,0,0);
 invalid.poll(true,320,30);check(invalid.fault&&!invalid.arm(),"invalid touch latch");
 std::cout<<"PASS digital session: "<<total<<" matched generated samples, rollover, panic, disarm, stall and invalid touch\n";
}
