#include "digital_session.hpp"
#include <cstdlib>
#include <cstdio>
using namespace phase;
static void check(bool v,const char* what){if(!v){std::fprintf(stderr,"FAIL %s\n",what);std::exit(1);}}
int main(){
    DigitalSession d;uint32_t now=0xfffffff0u;d.begin(now);
    check(d.arm(),"arm");d.poll(true,100,50,0);check(!d.surface.c.gate,"initial release barrier");
    d.poll(false,0,0,1);d.poll(true,100,50,2);check(d.surface.c.gate,"fresh contact");
    unsigned total=0;for(unsigned i=0;i<1000;++i){now+=1001;total+=d.service(now);}
    check(total==24024,"fractional cadence and wrap");
    d.poll(true,200,50,1003);now+=10000;check(d.service(now)==240&&d.peak>0,"actual audio");
    d.poll(true,300,230,1013);check(d.surface.c.panic&&!d.surface.c.gate&&d.peak==0,"drag panic");
    now+=10000;d.service(now);check(d.peak==0,"panic silence");
    d.poll(true,100,50,1023);now+=10000;d.service(now);check(d.peak==0&&!d.surface.c.gate,"held restart refused");
    d.poll(false,0,0,1033);d.poll(true,100,50,1034);now+=10000;d.service(now);check(d.peak>0,"fresh recovery");
    d.disarm();now+=1000;d.service(now);check(!d.armed&&d.peak==0,"disarm silence");
    check(d.arm(),"rearm");d.poll(true,100,50,1045);check(!d.surface.c.gate,"rearm barrier");
    d.poll(false,0,0,1046);d.poll(true,100,50,1047);now+=32000;check(d.service(now)==768,"bounded exact gap");
    now+=32001;check(d.service(now)==0&&d.fault&&!d.arm()&&d.peak==0,"latched gap");
    DigitalSession bad;bad.begin(0);bad.arm();bad.poll(false,0,0,0);bad.poll(true,-1,5,1);check(bad.fault&&!bad.arm(),"invalid input latch");
    for(int x: {10,210,240,270}){Surface s;s.touch(true,x,230);s.touch(true,300,230);check(s.c.panic&&!s.c.gate&&!s.c.loop,"toolbar panic priority");s.touch(true,100,50);check(!s.c.gate,"toolbar held barrier");s.touch(false,0,0);s.touch(true,100,50);check(s.c.gate&&!s.c.panic,"toolbar recovery");}
    std::printf("PASS digital cadence, six panic routes, disarm, invalid input, wrap and latched stall; %u samples\n",total);
}
