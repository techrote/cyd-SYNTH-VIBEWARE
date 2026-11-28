#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace membrane {
// Rectangular fixed-edge modal membrane, 16 modes, single owner for controls/DSP.
// All trig is performed at scene selection, touch, or snapshot, never in sample().
constexpr int rate=24000, width=320, height=240, modes=16;
constexpr float pi=3.14159265358979323846f;
struct Material { const char* name; float hz, decay, aspect, pickupX, pickupY; };
inline constexpr std::array<Material,6> materials{{
 {"Skin",95,0.38f,1.0f,.31f,.38f},{"Bronze",145,1.10f,.79f,.29f,.43f},
 {"Glass",260,.85f,1.37f,.43f,.29f},{"Wood",118,.18f,1.65f,.33f,.41f},
 {"Silk",65,.60f,.56f,.27f,.36f},{"Tension",205,.28f,2.0f,.39f,.33f}
}};
struct Mode { float x=0,y=0,c=1,s=0,pickup=0; };
struct Snapshot { std::array<float,modes> displacement{}; int px=0,py=0,scene=0; bool contact=false, rub=false; };
class Engine {
 std::array<Mode,modes> bank_{};
 int scene_=0,px_=0,py_=0; bool contact_=false, armed_=true;
 unsigned lease_=0, refractory_=0;
 bool rub_=false; uint32_t noise_=0x6d2b79f5u;
 std::array<float,modes> rubShape_{};
 void shape(int px,int py){
  const float u=float(px)/float(width-1),v=float(py-20)/float(height-41);
  for(int i=0;i<modes;++i)rubShape_[i]=std::sin(pi*(i/4+1)*u)*std::sin(pi*(i%4+1)*v);
 }
 void strike(int px,int py,float strength){
  const float u=float(px)/float(width-1),v=float(py-20)/float(height-41);
  for(int i=0;i<modes;++i){
   const int m=i/4+1,n=i%4+1;
   const float shape=std::sin(pi*m*u)*std::sin(pi*n*v);
   auto& q=bank_[i];
   q.y=std::clamp(q.y+strength*shape,-.75f,.75f);
  }
 }
public:
 Engine(){select(0);}
 void panic(){for(auto& q:bank_)q.x=q.y=0;contact_=false;armed_=false;lease_=refractory_=0;noise_=0x6d2b79f5u;}
 void select(unsigned scene){
  if(scene>=materials.size())return;
  panic();rub_=false;scene_=int(scene);const auto& p=materials[scene];
  for(int i=0;i<modes;++i){
   const int m=i/4+1,n=i%4+1;
   const float f=p.hz*std::sqrt((m*m+p.aspect*p.aspect*n*n)/(1+p.aspect*p.aspect));
   const float r=std::exp(-1.f/(rate*p.decay/(1.f+.13f*(m+n-2))));
   auto& q=bank_[i];q.c=r*std::cos(2*pi*f/rate);q.s=r*std::sin(2*pi*f/rate);
   q.pickup=std::sin(pi*m*p.pickupX)*std::sin(pi*n*p.pickupY)/(1.f+.2f*(m+n-2));
  }
 }
 // Only a confirmed release rearms after panic/lease/scene; invalid data is not a release.
 void touch(bool valid,bool down,int x,int y){
  if(!valid){contact_=false;armed_=false;lease_=0;return;}
  if(!down){contact_=false;armed_=true;lease_=0;return;}
  if(x<0||x>=width||y<0||y>=height){contact_=false;armed_=false;lease_=0;return;}
  if(!armed_)return;
  if(y<20){
   const unsigned next=unsigned(x)*materials.size()/width;
   const bool rub=next==unsigned(scene_)&&!rub_;
   select(next);rub_=rub;return;
  }
  if(y>=height-20){panic();return;}
  lease_=rate/8;
  if(rub_){
   if(!contact_){strike(x,y,.12f);shape(x,y);}
   else if(x!=px_||y!=py_)shape(x,y);
   contact_=true;px_=x;py_=y;return;
  }
  if(!contact_){strike(x,y,.22f);contact_=true;refractory_=rate/125;}
  else if(!refractory_){
   const int d=std::abs(x-px_)+std::abs(y-py_);
   if(d>=3){strike(x,y,std::min(.16f,.008f*d));refractory_=rate/125;}
   else return;
  } else return;
  px_=x;py_=y;
 }
 int16_t sample(){
  if(lease_&&!--lease_){contact_=false;armed_=false;}
  if(refractory_)--refractory_;
  float sum=0;
  if(rub_&&contact_){
   // Deterministic friction-like excitation, cached spatial coupling, bounded state.
   noise_^=noise_<<13;noise_^=noise_>>17;noise_^=noise_<<5;
   const float force=.0025f*(int(noise_&0xffffu)-32768)/32768.f;
   for(int i=0;i<modes;++i)bank_[i].y=std::clamp(bank_[i].y+force*rubShape_[i],-.75f,.75f);
  }
  for(auto& q:bank_){
   const float x=q.c*q.x-q.s*q.y,y=q.s*q.x+q.c*q.y;
   q.x=std::fabs(x)<1e-18f?0:x;q.y=std::fabs(y)<1e-18f?0:y;
   sum+=q.x*q.pickup;
  }
  // Bound output independently of accumulated modal excitation; no allocation or I/O.
  return int16_t(std::clamp(sum*.16f,-.72f,.72f)*32767.f);
 }
 void render(int16_t* out,unsigned count){for(unsigned i=0;i<count;++i)out[i]=sample();}
 Snapshot snapshot()const{Snapshot s;for(int i=0;i<modes;++i)s.displacement[i]=bank_[i].x;s.px=px_;s.py=py_;s.scene=scene_;s.contact=contact_;s.rub=rub_;return s;}
};
// 40x25 signed displacement grid from the same modes as audio; immutable per frame.
// Each display row expands the coarse grid without a full RGB565 framebuffer.
class Panel {
 std::array<int8_t,40*25> field_{}; Snapshot state_{};
public:
 void capture(const Snapshot& s){
  state_=s;std::array<std::array<float,4>,40> bx{};std::array<std::array<float,4>,25> by{};
  for(int x=0;x<40;++x)for(int m=0;m<4;++m)bx[x][m]=std::sin(pi*(m+1)*x/39.f);
  for(int y=0;y<25;++y)for(int n=0;n<4;++n)by[y][n]=std::sin(pi*(n+1)*y/24.f);
  for(int y=0;y<25;++y)for(int x=0;x<40;++x){float h=0;for(int i=0;i<modes;++i)h+=s.displacement[i]*bx[x][i/4]*by[y][i%4];field_[y*40+x]=int8_t(std::clamp(h*100.f,-127.f,127.f));}
 }
 bool row(int y,uint16_t* out)const{
  if(y<0||y>=height||!out)return false;
  for(int x=0;x<width;++x){
   uint16_t c;
   if(y<20){const int p=x*6/width;c=p==state_.scene?(state_.rub?0x07ff:0x6fba):0x2104;if(x==((p*width+5)/6))c=0xffff;}
   else if(y>=height-20)c=0x7800;
   else {const int h=field_[(y-20)*25/(height-40)*40+x*40/width];const unsigned a=unsigned(std::abs(h));c=uint16_t(h>=0?((a/5)<<11)|((a/3)<<5)|4:((a/12)<<11)|((a/4)<<5)|(a/5));
    if(state_.contact&&std::abs(x-state_.px)+std::abs(y-state_.py)<6)c=0xffff;}
   out[x]=c;
  }return true;
 }
};
}
