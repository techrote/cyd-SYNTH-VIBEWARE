#include "desktop_audio.hpp"
#include <cassert>
#include <cstdio>
using namespace chronocyd;
struct Fixture {
 Input in;Runtime r;DesktopQueue q;unsigned mask=0,resets=0,writes=0;bool resetOK=true,writeOK=true,panicFill=false,panicWrite=false;uint32_t now=1;
 int16_t pcm[128]{};
 void event(bool down,int x=170,int y=220){assert(in.send(down,x,y,now));}
 void tap(int x=170){event(true,x);event(false);}
 void run(){q.service(r,in,3,[&]{return now;},[&]{++resets;if(resetOK)mask=0;return resetOK;},[&](unsigned i){return (mask&(1u<<i))!=0;},[&](unsigned){r.render(in,now,pcm,128);if(panicFill){panicFill=false;in.emergency();}},[&](unsigned i){++writes;mask|=1u<<i;if(panicWrite){panicWrite=false;in.emergency();}return writeOK;});}
 void start(){tap();run();assert(r.engine.playing);bool sound=false;for(int k=0;k<40;++k){mask=0;run();sound|=std::any_of(pcm,pcm+128,[](int16_t v){return v!=0;});}assert(sound);}
};
int main(){
 for(unsigned mask=0;mask<8;++mask){
  Fixture f;f.start();f.mask=mask;auto w=f.writes;f.in.emergency();f.run();assert(f.resets==1&&f.mask==0&&f.writes==w&&!f.r.engine.playing);
  f.event(true);f.run();assert(!f.r.engine.playing);f.event(false);f.tap();f.run();assert(f.r.engine.playing);
  f.mask=mask;w=f.writes;f.tap();f.tap();f.run();assert(f.resets==2&&f.writes==w&&f.r.engine.playing); // stop/start in one pump
  f.mask=mask;w=f.writes;f.tap(210);f.run();assert(f.resets==3&&f.writes==w&&!f.r.engine.playing);
 }
 {Fixture f;f.start();f.mask=7;f.event(false);f.run();assert(f.resets==0&&f.r.engine.playing);}
 {Fixture f;f.start();f.mask=0;auto w=f.writes;f.panicFill=true;f.run();assert(f.resets==1&&f.writes==w&&f.mask==0);}
 {Fixture f;f.start();f.mask=0;auto w=f.writes;f.panicWrite=true;f.run();assert(f.resets==1&&f.writes==w+1&&f.mask==0);}
 {Fixture f;f.start();f.mask=7;f.resetOK=false;auto w=f.writes;f.in.emergency();f.run();f.mask=0;f.run();assert(f.q.failed&&f.writes==w);}
 {Fixture f;f.start();f.mask=0;auto w=f.writes;f.writeOK=false;f.run();f.run();assert(f.q.failed&&f.resets==1&&f.writes==w+1);}
 {Fixture f;f.start();f.mask=7;for(int i=0;i<31;++i)f.event(true,50,12);assert(!f.in.send(true,50,12,f.now));f.run();assert(f.resets==1&&!f.r.engine.playing);}
 std::puts("PASS: 8 occupancy masks x panic/stop-restart/reset, held-contact inhibition, ordinary release, panic during fill/write, reset/write failure, overflow");
}
