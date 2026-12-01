#include "runtime.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <climits>
using namespace xenobio;
static unsigned checks=0;
static void check(bool ok,const char* what){++checks;if(!ok){std::fprintf(stderr,"FAIL %s\n",what);std::exit(1);}}
static void bounded(const Engine &e){
 check(e.population()<=capacity,"capacity");for(auto f:e.food)check(f<=100,"food");for(auto f:e.fertility)check(f<=100,"fertility");for(auto f:e.scent)check(f<=100,"scent");
 for(auto p:e.a)check(p.e>=0&&p.e<=100&&p.s>=0&&p.s<3&&p.x>=0&&p.x<W&&p.y>=0&&p.y<H&&p.pulse<28,"organism");
 check(e.events<=4,"voice admission");
}
int main(){
 // A consumer cannot attribute ecological species only to colour: trophic roles differ.
 Engine grazer,cultivator;grazer.reset(2);grazer.a.fill({});grazer.food.fill(70);grazer.a[0]={8,5,50,0};cultivator=grazer;cultivator.a[0].s=2;
 for(unsigned i=0;i<24;++i){grazer.tick();cultivator.tick();}
 check(grazer.scent!=cultivator.scent,"grazers leave huntable memory");check(grazer.fertility!=cultivator.fertility,"cultivators shape future resources");
 // Force prey and hunter into the same known cell with attraction, then prove transfer.
 Engine hunt;hunt.reset(2);hunt.a.fill({});hunt.food.fill(0);hunt.fertility.fill(0);hunt.a[0]={8,5,50,1};hunt.a[1]={8,5,70,0};hunt.mode=1;hunt.held=true;hunt.tx=8;hunt.ty=5;hunt.lease=4;
 for(unsigned i=0;i<20&&hunt.hunts==0;++i){hunt.touch(170,130,true);hunt.tick();}
 check(hunt.hunts>0,"predation transfers energy");check(hunt.notes>0,"predation has causal voice");
 Engine fedHunter;fedHunter.reset(2);fedHunter.a.fill({});fedHunter.food.fill(100);fedHunter.a[0]={8,5,100,1};fedHunter.a[1]={8,5,70,0};fedHunter.tick();check(fedHunter.hunts==0,"satiated hunters spare prey");
 Engine coexist;coexist.reset(2);for(int i=0;i<240;++i)coexist.tick();std::array<unsigned,3> counts{};for(auto p:coexist.a)if(p.e>0)++counts[p.s];check(counts[0]>0&&counts[1]>0&&counts[2]>0,"balanced unperturbed trophic coexistence witness");
 Engine sym;sym.reset(2);sym.a.fill({});sym.food.fill(0);sym.food[5*W+8]=100;sym.a[0]={8,5,70,2};sym.a[1]={8,5,70,0};sym.ticks=7;sym.tick();check(sym.symbioses>0,"cultivator/grazer symbiosis");
 Engine memory;memory.reset(2);memory.touch(200,230,true);memory.touch(160,120,true);for(int i=0;i<4;++i)memory.tick();memory.release();
 Engine fed;fed.reset(2);check(memory.fertility!=fed.fertility,"disturbance persists after release");
 Engine dead;dead.reset(2);dead.a.fill({});dead.touch(160,120,true);dead.tick();check(dead.recoveries==1&&dead.population()==1&&dead.a[0].s==2,"feed recovers extinction");
 dead.stop();auto before=dead.ticks;for(int i=0;i<rate;++i)check(dead.sample()==0,"panic sample");check(dead.ticks==before,"panic halts ecology");
 for(int scene=0;scene<6;++scene){Engine e;e.reset(scene);for(int i=0;i<12000;++i){
  if(i%97==0){e.touch((i/97%3)*80,230,true);e.touch((i*17)%320,20+(i*23)%200,true);}if(i%97==5)e.release();e.tick();bounded(e);
 }for(int bad:{INT_MIN,-1,320,INT_MAX}){e.touch(bad,100,true);check(!e.held,"malformed x cancels");e.touch(100,bad,true);check(!e.held,"malformed y cancels");}}
 // rendering is pure, row bounded, and reflects memory independently of agents.
 Engine view;view.reset(2);view.a.fill({});std::array<uint16_t,322> row{};row.front()=0x1234;row.back()=0xabcd;view.render(110,row.data()+1);auto original=row;view.fertility.fill(100);view.scent.fill(100);view.render(110,row.data()+1);check(row!=original,"field memory visible");
 for(int y=-1;y<=240;++y){view.render(y,row.data()+1);check(row.front()==0x1234&&row.back()==0xabcd,"row bounds");}
 check(sizeof(Engine)<2048,"bounded core storage");std::printf("PASS %u ecology checks, Engine=%zu Runtime=%zu bytes; 72000 ecological ticks, not physical timing\n",checks,sizeof(Engine),sizeof(Runtime));
}
