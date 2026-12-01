#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include "wave_table.hpp"
namespace morphogen {
constexpr int width=320,height=240,columns=40,rows=25,cells=columns*rows,rate=24000;
constexpr int fieldTop=20,fieldBottom=220,one=4096,voices=4;
struct Scene { const char* name; uint16_t feed,kill,diffusionU,diffusionV; uint16_t base; uint8_t seeds; bool lab; };
inline constexpr std::array<Scene,6> scenes{{
 {"Coral",2425,3867,10486,5243,110,8,false},
 {"Mitosis",2359,4063,10486,5243,147,5,false},
 {"Labyrinth",3932,4063,10486,5243,82,12,false},
 {"Frontier",1442,3342,11796,5898,98,3,false},
 {"Islands",1901,3736,10486,5243,130,16,false},
 {"Metabolism",1835,3604,11796,3932,65,9,true}
}};
enum class Tool : uint8_t { Seed, Inhibit, Probe };
struct Probe { uint8_t x=0,y=0; uint16_t edge=0,flux=0; int16_t direction=0; };
struct Snapshot {
 std::array<uint16_t,cells> reagent{};
 std::array<Probe,voices> probes{};
 uint32_t steps=0; uint16_t activity=0;
 uint8_t scene=0,selectedProbe=0; Tool tool=Tool::Seed;
 int16_t touchX=0,touchY=0; bool contact=false,running=false;
};
class Engine {
 std::array<uint16_t,cells> u_{},v_{},nextU_{},nextV_{};
 std::array<Probe,voices> probes_{};
 struct Voice { uint32_t phase=0,increment=0,target=0; int32_t amplitude=0,goal=0; };
 std::array<Voice,voices> voices_{};
 uint32_t steps_=0,noise_=1; unsigned row_=0,quantum_=0,lease_=0;
 int px_=160,py_=120; unsigned scene_=0,probe_=0; Tool tool_=Tool::Seed;
 bool down_=false,armed_=true,running_=false;
 uint16_t activity_=0;
 static int at(int x,int y){return ((y+rows)%rows)*columns+(x+columns)%columns;}
 uint32_t random(){noise_^=noise_<<13;noise_^=noise_>>17;noise_^=noise_<<5;return noise_;}
 void brush(int x,int y,bool inhibit,int radius=2){
  for(int j=-radius;j<=radius;++j)for(int i=-radius;i<=radius;++i){
   if(i*i+j*j>radius*radius)continue;
   const auto p=at(x+i,y+j);
   if(inhibit){u_[p]=one;v_[p]=0;}
   else {u_[p]=one/2;v_[p]=std::max<uint16_t>(v_[p],one/3+uint16_t((random()>>24)&255));}
  }
 }
 void reactionRow(){
  const auto& s=scenes[scene_];
  for(int x=0;x<columns;++x){
   const int p=int(row_)*columns+x,u=u_[p],v=v_[p];
   int lu=-20*u,lv=-20*v;
   for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i){
    if(!i&&!j)continue;
    const int weight=(!i||!j)?4:1,k=at(x+i,int(row_)+j);
    lu+=weight*int(u_[k]);lv+=weight*int(v_[k]);
   }
   const int reaction=int((int64_t(u)*v*v)/(int64_t(one)*one));
   int feed=s.feed;
   // LAB environmental memory: population changes bounded incoming resource.
   if(s.lab)feed+=int((steps_/120)%2?activity_:-int(activity_))/8;
   feed=std::clamp(feed,800,5000);
   const int du=int(int64_t(s.diffusionU)*lu/(20*65536))-reaction+int(int64_t(feed)*(one-u)/65536);
   const int dv=int(int64_t(s.diffusionV)*lv/(20*65536))+reaction-int(int64_t(feed+s.kill)*v/65536);
   nextU_[p]=uint16_t(std::clamp(u+du,0,one));
   nextV_[p]=uint16_t(std::clamp(v+dv,0,one));
  }
  if(++row_!=rows)return;
  row_=0;u_.swap(nextU_);v_.swap(nextV_);++steps_;
  if(down_&&tool_!=Tool::Probe)brush(px_/8,(py_-fieldTop)/8,tool_==Tool::Inhibit,tool_==Tool::Seed?1:2);
  uint32_t population=0;
  for(auto v:v_)population+=v;
  activity_=uint16_t(population/cells);
  for(unsigned i=0;i<voices;++i){
   auto& p=probes_[i];int edge=0,mean=0;
   for(int y=-2;y<=2;++y)for(int x=-2;x<=2;++x){
    const int a=v_[at(p.x+x,p.y+y)];mean+=a;
    edge+=std::abs(a-int(v_[at(p.x+x+1,p.y+y)]));
    edge+=std::abs(a-int(v_[at(p.x+x,p.y+y+1)]));
   }
   const auto flux=uint16_t(std::min(4096,std::abs(mean/25-int(p.flux))));
   p.flux=uint16_t(mean/25);p.edge=uint16_t(std::min(4096,edge/25));
   p.direction=int16_t(int(v_[at(p.x+1,p.y)])-int(v_[at(p.x-1,p.y)]));
   constexpr std::array<unsigned,8> ratios{{256,288,320,384,432,512,576,640}};
   const unsigned degree=std::min(7u,unsigned(p.edge/210+flux/96));
   const unsigned hz=unsigned(s.base)*ratios[degree]/256*(i==3?2:1)+unsigned(std::abs(p.direction))/256;
   voices_[i].target=uint32_t((uint64_t(hz)<<32)/rate);
   voices_[i].goal=running_?std::min(6500,int(p.edge)*6+int(flux)*14+100):0;
  }
 }
 static int oscillator(uint32_t phase){
  const auto i=phase>>24,frac=(phase>>8)&65535u;
  return int(wave[i])+int((int64_t(int(wave[i+1])-int(wave[i]))*frac)/65536);
 }
public:
 Engine(){reset(0,1);}
 void reset(unsigned scene=0,uint32_t seed=1){
  scene_=scene<scenes.size()?scene:0;noise_=seed?seed:1;steps_=row_=quantum_=lease_=0;
  down_=false;armed_=true;running_=false;probe_=0;tool_=Tool::Seed;activity_=0;
  u_.fill(one);v_.fill(0);nextU_.fill(one);nextV_.fill(0);voices_={};
  probes_={{{10,8,0,0,0},{29,8,0,0,0},{10,17,0,0,0},{29,17,0,0,0}}};
  for(unsigned i=0;i<scenes[scene_].seeds;++i){
   const int x=int(random()%columns);const int y=int(random()%rows);brush(x,y,false,2);
  }
 }
 void select(unsigned scene){if(scene>=scenes.size())return;reset(scene,0x91e10da5u+scene);armed_=false;}
 void panic(){running_=false;down_=false;armed_=false;lease_=0;for(auto& v:voices_)v.amplitude=v.goal=0;}
 void touch(bool valid,bool down,int x,int y){
  if(!valid){panic();return;}
  if(!down){down_=false;armed_=true;lease_=0;return;}
  if(x<0||x>=width||y<0||y>=height){panic();return;}
  if(y>=fieldBottom&&x>=240){panic();return;}
  if(!armed_)return;
  const bool fresh=!down_;
  if(fresh&&y<fieldTop){select(unsigned(x)*scenes.size()/width);return;}
  if(fresh&&y>=fieldBottom){tool_=Tool(std::min(2,x/80));down_=false;lease_=0;return;}
  if(y<fieldTop||y>=fieldBottom)return;
  px_=x;py_=y;lease_=rate/8;
  if(tool_==Tool::Probe){
   if(fresh)probe_=(probe_+1)%voices;
   probes_[probe_].x=uint8_t(x/8);probes_[probe_].y=uint8_t((y-fieldTop)/8);
  }else if(fresh||!down_)brush(x/8,(y-fieldTop)/8,tool_==Tool::Inhibit);
  down_=true;running_=true;
 }
 int16_t sample(){
  if(lease_&&!--lease_)panic();
  if(++quantum_==16){quantum_=0;reactionRow();}
  int32_t sum=0;
  for(auto& v:voices_){
   v.increment=uint32_t(int64_t(v.increment)+(int64_t(v.target)-v.increment)/128);
   v.amplitude+=(v.goal-v.amplitude)/64;
   if(!running_)v.amplitude=0;
   v.phase+=v.increment;
   sum+=int32_t(int64_t(oscillator(v.phase))*v.amplitude/32768);
  }
  return int16_t(std::clamp(sum,-26000,26000));
 }
 void render(int16_t* out,size_t count){if(!out)return;for(size_t i=0;i<count;++i)out[i]=sample();}
 Snapshot snapshot()const{
  Snapshot s;s.reagent=v_;s.probes=probes_;s.steps=steps_;s.activity=activity_;s.scene=uint8_t(scene_);
  s.selectedProbe=uint8_t(probe_);s.tool=tool_;s.touchX=int16_t(px_);s.touchY=int16_t(py_);s.contact=down_;s.running=running_;return s;
 }
 bool invariant()const{
  for(auto x:u_)if(x>one)return false;
  for(auto x:v_)if(x>one)return false;
  for(auto x:nextU_)if(x>one)return false;
  for(auto x:nextV_)if(x>one)return false;
  return row_<rows&&quantum_<16&&scene_<scenes.size()&&probe_<voices;
 }
};
static_assert(sizeof(Engine)<10000,"MORPHOGEN core must remain below 10 KB; no framebuffer or PSRAM");
class Panel {
 Snapshot s_{};
 static uint16_t rgb(unsigned r,unsigned g,unsigned b){return uint16_t((std::min(r,31u)<<11)|(std::min(g,63u)<<5)|std::min(b,31u));}
public:
 void capture(const Snapshot& s){s_=s;}
 bool row(int y,uint16_t* out)const{
  if(!out||y<0||y>=height)return false;
  for(int x=0;x<width;++x){
   uint16_t color=0;
   if(y<fieldTop){
    const auto scene=unsigned(x)*scenes.size()/width;color=scene==s_.scene?0xffff:0x2104;
    constexpr uint8_t digits[6][7]={{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14}};
    const int dx=x-int(scene*width/scenes.size())-24,dy=y-6;
    if(dx>=0&&dx<5&&dy>=0&&dy<7&&(digits[scene][dy]&(16u>>dx)))color=scene==s_.scene?0x0000:0xffe0;
    if(x%53<2)color=0;
   }else if(y>=fieldBottom){
    const int zone=x/80,dx=x%80-40,dy=y-230;color=zone==3?0xa000:(zone==int(s_.tool)?0x07ff:0x2104);
    const int d=dx*dx+dy*dy;
    const bool mark=zone==0?d<16:(zone==1?(d>20&&d<40):(zone==2?((dx==0||dy==0)&&d<42):(std::abs(dx)==std::abs(dy)&&d<60)));
    if(mark)color=0xffff;
    if(x%80<2)color=0;
   }else{
    const int cx=x/8,cy=(y-fieldTop)/8,p=cy*columns+cx;
    const unsigned a=s_.reagent[p],b=s_.reagent[cy*columns+(cx+1)%columns];
    const unsigned c=s_.reagent[((cy+1)%rows)*columns+cx],d=s_.reagent[((cy+1)%rows)*columns+(cx+1)%columns];
    const unsigned fx=x%8,fy=(y-fieldTop)%8;
    const unsigned value=((a*(8-fx)+b*fx)*(8-fy)+(c*(8-fx)+d*fx)*fy)/64,next=b;
    const unsigned edge=unsigned(std::abs(int(value)-int(next)));
    const unsigned t=std::min(255u,value/8);
    color=rgb((t*t)/2500+edge/180,3+t/6,2+(255-t)/32+edge/240);
    for(unsigned i=0;i<voices;++i){
     const auto& q=s_.probes[i];const int dx=std::abs(x-(q.x*8+4)),dy=std::abs(y-(q.y*8+fieldTop+4));
     if((dx<=6&&dy==0)||(dy<=6&&dx==0)||((dx==7||dy==7)&&dx<=7&&dy<=7))color=i==s_.selectedProbe?0xffff:0xffe0;
    }
    if(s_.contact){const int dx=x-s_.touchX,dy=y-s_.touchY,d=dx*dx+dy*dy;if(d>100&&d<145)color=s_.tool==Tool::Inhibit?0xf800:0xffff;}
   }
   if(!s_.running&&y==fieldTop)color=0xf800;
   out[x]=color;
  }
  return true;
 }
};
}
