#include "desktop_audio.hpp"
#include <cassert>
#include <iostream>
using namespace portx;
struct Device {
  Exchange& bus;
  bool occupied[3]{};
  unsigned resets=0,writes=0;
  bool fail_reset=false,fail_write=false,panic_in_write=false;
  bool available(unsigned i){return !occupied[i];}
  bool reset(){++resets;if(fail_reset)return false;for(auto& x:occupied)x=false;return true;}
  bool write(unsigned i){++writes;if(fail_write)return false;occupied[i]=true;if(panic_in_write){panic_in_write=false;bus.stop();}return true;}
};
static bool sound(const int16_t (&pcm)[3][128]){for(const auto& b:pcm)for(auto v:b)if(v)return true;return false;}
int main(){
  unsigned cases=0;
  for(unsigned depth=0;depth<=3;++depth)for(bool restart:{false,true}){
    Exchange q;Engine e;DesktopAudio p;Device d{q};int16_t pcm[3][128]{};
    q.send(true,100,30);assert(p.step(q,e,pcm,d)==DesktopResult::queued);assert(sound(pcm));
    for(unsigned i=0;i<3;++i)d.occupied[i]=i<depth;
    q.stop();if(restart)q.send(true,160,40);
    const auto before=d.writes;
    assert(p.step(q,e,pcm,d)==DesktopResult::drained);assert(d.resets==1&&d.writes==before);
    for(bool v:d.occupied)assert(!v);
    assert(p.step(q,e,pcm,d)==DesktopResult::queued);assert(sound(pcm)==restart);++cases;
  }
  {Exchange q;Engine e;DesktopAudio p;Device d{q};int16_t pcm[3][128]{};
   q.send(true,100,30);assert(p.step(q,e,pcm,d)==DesktopResult::queued);
   q.stop();d.fail_reset=true;const auto before=d.writes;
   assert(p.step(q,e,pcm,d)==DesktopResult::failed);q.send(true,130,40);
   assert(p.step(q,e,pcm,d)==DesktopResult::failed&&d.writes==before);}
  {Exchange q;Engine e;DesktopAudio p;Device d{q};int16_t pcm[3][128]{};
   q.send(true,100,30);d.panic_in_write=true;
   assert(p.step(q,e,pcm,d)==DesktopResult::drained&&d.writes==1&&d.resets==1);
   assert(p.step(q,e,pcm,d)==DesktopResult::queued&&!sound(pcm));}
  {Exchange q;Engine e;DesktopAudio p;Device d{q};int16_t pcm[3][128]{};
   q.send(true,100,30);assert(p.step(q,e,pcm,d)==DesktopResult::queued);
   for(auto& v:d.occupied)v=false;
   q.send(false,100,30);assert(p.step(q,e,pcm,d)==DesktopResult::queued&&sound(pcm)&&d.resets==0);}
  {Exchange q;Engine e;DesktopAudio p;Device d{q};int16_t pcm[3][128]{};
   d.fail_write=true;assert(p.step(q,e,pcm,d)==DesktopResult::failed);assert(p.step(q,e,pcm,d)==DesktopResult::failed&&d.writes==1);}
  std::cout<<"PASS "<<cases<<" occupancy/restart cases; failed reset/write, panic during write, ordinary release tail\n";
}
