#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
namespace xenobio {
constexpr int rate=24000, tick_samples=1200, W=16, H=10, N=W*H, capacity=24;
// Grazer, hunter and cultivator. Fixed capacities; ecological state owns sound.
struct Agent { int x=0,y=0,e=0,s=0; unsigned age=0,pulse=0; };
struct Voice { uint32_t phase=0,step=0; int amp=0,species=0; };
struct Scene { int count, food, growth, cost; uint32_t seed; };
constexpr Scene scenes[]={{4,22,1,10,11},{22,75,3,3,23},{12,45,1,7,37},{12,25,1,8,53},{16,9,1,9,71},{3,12,2,5,97}};
struct Engine {
 std::array<uint8_t,N> food{},fertility{},scent{};
 std::array<Agent,capacity> a{};
 std::array<Voice,8> v{};
 uint32_t rng=1,ticks=0,births=0,deaths=0,moves=0,notes=0;
 uint32_t hunts=0,symbioses=0,grazes=0,recoveries=0;
 int scene=0,until=tick_samples,mode=0,tx=0,ty=0,lease=0,events=0;
 bool held=false,panic=false,interactions=true;
 uint32_t random(){ rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; return rng; }
 int population() const { int n=0; for(auto p:a) n+=p.e>0; return n; }
 void reset(int id){ *this=Engine{}; scene=std::clamp(id,0,5); const auto c=scenes[scene]; rng=c.seed;
  for(int i=0;i<N;++i){food[i]=uint8_t(c.food+random()%16);fertility[i]=uint8_t(scene==4?8:24+random()%24);}
  for(int i=0;i<c.count;++i) a[i]={int(random()%W),int(random()%H),int(32+random()%44),(i%6==3?1:(i%6==1||i%6==5?2:0))};
 }
 void stop(){ panic=true; held=false; lease=0; for(auto &q:v) q={}; }
 void touch(int x,int y,bool down){
  if(x<0||x>=320||y<0||y>=240){release();return;}
  if(y>=220&&x>=280){stop();return;}
  if(down){ if(y<20){reset(x*6/320);return;} if(y>=220){if(x>=240){reset(scene);return;} mode=x/80;release();return;} }
  if(panic||(!down&&!held)||y<20||y>=220){release();return;}
  held=true;tx=x/20;ty=(y-20)/20;lease=4;
 }
 void release(){held=false;lease=0;}
 void sound(int x,int species,int kind,int energy=50){
  if(events>=4||panic)return;
  Voice *q=&v[0];for(auto &z:v) if(z.amp<q->amp)q=&z;
  if(q->amp>200)return;
  // Energy and place alter real event voices; no random note clock.
  const int hz=110+x*19+species*83+kind*127+std::clamp(energy,0,100)/3;
  *q={0x40000000u,uint32_t((uint64_t(hz)<<32)/rate),kind==1?1400:900,species};++events;++notes;
 }
 static int distance(int x,int y,int u,int w){return std::abs(x-u)+std::abs(y-w);}
 void tick(){
  if(panic)return;
  ++ticks;events=0;const auto c=scenes[scene];
  const int growth=scene==3&&((ticks/40)&1)?4:c.growth;
  for(int j=0;j<N;++j){
   food[j]=uint8_t(std::min(100,int(food[j])+growth+(interactions?fertility[j]/32:0)));
   if(scent[j])--scent[j];
   if((ticks&15u)==0&&fertility[j])--fertility[j];
  }
  if(held&&lease>0){
   for(int y=0;y<H;++y)for(int x=0;x<W;++x)if(distance(x,y,tx,ty)<=2){const int j=y*W+x;
    if(mode==0){food[j]=uint8_t(std::min(100,int(food[j])+18));fertility[j]=uint8_t(std::min(100,int(fertility[j])+5));}
    if(mode==2){food[j]=uint8_t(std::max(0,int(food[j])-25));fertility[j]=uint8_t(std::max(0,int(fertility[j])-12));scent[j]=0;}
   }
   // Extinction is playable: FEED seeds one cultivator, never an automatic reset.
   if(mode==0&&population()==0){a[0]={tx,ty,50,2};++recoveries;sound(tx,2,1);}
  }
  std::array<bool,capacity> existed{};for(int i=0;i<capacity;++i)existed[i]=a[i].e>0;
  for(int turn=0;turn<capacity;++turn){const int i=(turn+int(ticks%capacity))%capacity;
   if(!existed[i]||a[i].e<=0)continue;
   auto &p=a[i];
   p.age=std::min(100000u,p.age+1);
   int bx=p.x,by=p.y,best=-10000;
   constexpr int dx[]={0,1,0,-1,0},dy[]={0,0,1,0,-1};
   for(int j=0;j<5;++j){const int stride=interactions&&p.s==1?2:1;int x=p.x+dx[j]*stride,y=p.y+dy[j]*stride;if(x<0||x>=W||y<0||y>=H)continue;
    int score=int(food[y*W+x])+int(random()%13);
    if(interactions){
     if(p.s==1)score=score/4+scent[y*W+x]/2;
     if(p.s==2)score+=int(fertility[y*W+x])/2;
     for(int k=0;k<capacity;++k)if(k!=i&&a[k].e>0){const auto &q=a[k];int d=distance(x,y,q.x,q.y);
      if(p.s==1&&q.s==0&&d<5)score+=(5-d)*24;
      if(p.s==0&&q.s==1&&d<3)score-=(3-d)*28;
      if(d==0)score+=p.s==q.s?-9:((p.s==0&&q.s==2)||(p.s==2&&q.s==0)?12:-12);
     }
    }
    if(held&&mode!=0)score+=(mode==1?-12:12)*distance(x,y,tx,ty);
    if(score>best){best=score;bx=x;by=y;}
   }
   if(bx!=p.x||by!=p.y)++moves;
   p.x=bx;p.y=by;const int cell=p.y*W+p.x;
   auto &f=food[cell];int eat=std::min(interactions&&p.s==1?3:10,int(f));f=uint8_t(f-eat);
   const int cost=interactions&&p.s==1?std::max(2,c.cost/2):c.cost;
   p.e=std::clamp(p.e+eat-cost,0,100);
   if(interactions){
    if(p.s==0){scent[cell]=uint8_t(std::min(100,int(scent[cell])+16));++grazes;}
    if(p.s==2)fertility[cell]=uint8_t(std::min(100,int(fertility[cell])+9));
    if(p.s==1&&p.e<65)for(int k=0;k<capacity;++k)if(k!=i&&a[k].e>0&&a[k].s==0&&distance(a[k].x,a[k].y,p.x,p.y)<=1){
     auto &prey=a[k];const int bite=std::min(12,prey.e);prey.e-=bite;p.e=std::min(100,p.e+bite);++hunts;sound(p.x,p.s,3,p.e);
     if(prey.e==0){++deaths;fertility[cell]=uint8_t(std::min(100,int(fertility[cell])+12));}break;
    }
    if(p.s==2&&(ticks&7u)==0)for(int k=0;k<capacity;++k)if(a[k].e>0&&a[k].s==0&&a[k].x==p.x&&a[k].y==p.y){
     a[k].e=std::min(100,a[k].e+5);p.e=std::min(100,p.e+5);++symbioses;sound(p.x,p.s,0,p.e);break;
    }
   }
   if(p.e<=0){p.e=0;++deaths;fertility[cell]=uint8_t(std::min(100,int(fertility[cell])+8));sound(p.x,p.s,2);continue;}
   p.pulse+=unsigned(eat);
   if(p.pulse>=28){p.pulse-=28;sound(p.x,p.s,0,p.e);}
   if(interactions&&p.e>=90&&p.age>=32){for(int k=0;k<capacity;++k)if(!existed[k]&&a[k].e==0){
    p.e-=40;p.age=0;a[k]={p.x,p.y,40,p.s};++births;sound(p.x,p.s,1,p.e);break;
   }}
  }
  if(held&&--lease==0)held=false;
 }
 static int triangle(uint32_t phase){const int u=int(phase>>16);return u<32768?u*2-32768:98303-u*2;}
 int16_t sample(){
  if(panic)return 0;
  if(--until==0){until=tick_samples;tick();}
  int sum=0;for(auto &q:v){if(q.amp<=0)continue;const int tri=triangle(q.phase);
   const int raw=q.species==1?(tri+triangle(q.phase*3u))/2:q.species==2?(tri*3+triangle(q.phase*2u))/4:tri;
   sum+=raw*q.amp/32768;q.phase+=q.step;--q.amp;
  }
  return int16_t(sum);
 }
 void render(int y,uint16_t *out)const{
  if(y<0||y>=240)return;
  constexpr uint16_t colors[]={0xfca0,0x4e9f,0xe35f};
  for(int x=0;x<320;++x){uint16_t c=0;
   if(y<20)c=x*6/320==scene?0x7bef:0x2104;
   else if(y>=220)c=x>=280?(panic?0xf800:0x7800):x>=240?0x7bef:x/80==mode?0x4e9f:0x2104;
   else {int gx=x/20,gy=(y-20)/20,j=gy*W+gx;c=uint16_t((scent[j]/13)<<11|(food[j]/3)<<5|fertility[j]/7);
    if(x%20==0||(y-20)%20==0)c=0x0841;
    if(fertility[j]>=64&&x%20==3&&(y-20)%20>=14)c=0x3a8f;
    if(held&&distance(gx,gy,tx,ty)<=2&&(x%20==1||(y-20)%20==1))c=0xffff;
   }
   out[x]=c;
  }
  if(y>=20&&y<220)for(auto p:a)if(p.e>0&&p.y==(y-20)/20){int yy=(y-20)%20-10,r=2+p.e/17;
   for(int xx=-r;xx<=r;++xx){
    const bool inside=p.s==1?std::abs(xx)+std::abs(yy)<=r:p.s==2?(std::abs(xx)<=1&&std::abs(yy)<=r)||(std::abs(yy)<=1&&std::abs(xx)<=r):xx*xx+yy*yy<=r*r;
    if(inside)out[p.x*20+10+xx]=colors[p.s];
   }
  }
 }
};
}
