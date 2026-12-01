#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "numeric_table.hpp"
#if defined(__FAST_MATH__)
#error MEMBRANE requires strict floating-point semantics
#endif
#if defined(__clang__)
#pragma clang fp contract(off)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC optimize ("fp-contract=off")
#endif
namespace membrane {
// Rectangular fixed-edge modal membrane, 16 modes, single owner for controls/DSP.
// Audio coefficients are frozen; visual trig remains in snapshot rasterization.
constexpr int rate=24000, width=320, height=240, modes=16;
constexpr float pi=3.14159265358979323846f;
struct Material { const char* name; float hz, decay, aspect, pickupX, pickupY; };
inline constexpr std::array<Material,6> materials{{
 {"Skin",95,0.38f,1.0f,.31f,.38f},{"Bronze",145,1.10f,.79f,.29f,.43f},
 {"Glass",260,.85f,1.37f,.43f,.29f},{"Wood",118,.18f,1.65f,.33f,.41f},
 {"Silk",65,.60f,.56f,.27f,.36f},{"Tension",205,.28f,2.0f,.39f,.33f}
}};
struct Mode { float x=0,y=0,c=1,s=0,pickup=0; };
struct Pin { uint16_t x=0,y=20; bool active=false; };
struct Snapshot {
 std::array<float,modes> displacement{};
 std::array<Pin,3> pins{};
 int px=0,py=0,scene=0,stretchX=128,stretchY=128;
 unsigned gesture=0;
 bool contact=false, rub=false;
};
class Engine {
 std::array<Mode,modes> bank_{};
 int scene_=0,px_=0,py_=0; bool contact_=false, armed_=true;
 unsigned lease_=0, refractory_=0;
 bool rub_=false; uint32_t noise_=0x6d2b79f5u;
 std::array<float,modes> rubShape_{};
 std::array<float,modes> targetC_{},targetS_{},damping_{};
 std::array<Pin,3> pins_{};
 int stretchX_=128,stretchY_=128;
 unsigned gesture_=0,nextPin_=0;
 bool prepared_=false;
 // Control-side preparation only. Preserve the frozen unprepared poles;
 // rotate their frequencies with a bounded small-angle approximation.
 void prepare(){
  prepared_=true;
  const float tx=stretchX_/128.f,ty=stretchY_/128.f;
  for(int i=0;i<modes;++i){
   const unsigned offset=2080+(scene_*modes+i)*3;
   const float c=numericTable[offset],s=numericTable[offset+1];
   const float m=float(i/4+1),n=float(i%4+1);
   const float ratio=std::sqrt((m*m*tx*tx+n*n*ty*ty)/(m*m+n*n));
   const float angle=s*(ratio-1.f),a2=angle*angle;
   const float sn=angle*(1.f-a2/6.f+a2*a2/120.f);
   const float cs=1.f-a2/2.f+a2*a2/24.f-a2*a2*a2/720.f;
   const float tc=c*cs-s*sn,ts=s*cs+c*sn;
   const float norm=std::sqrt((c*c+s*s)/(tc*tc+ts*ts));
   targetC_[i]=tc*norm;targetS_[i]=ts*norm;
   float loss=0;
   for(const auto& p:pins_)if(p.active){
    const float b=numericTable[p.x*4+i/4]*numericTable[1280+(p.y-20)*4+i%4];
    loss+=.0025f*b*b;
   }
   damping_[i]=1.f-std::min(.006f,loss);
  }
 }
 void stretch(int x,int y){
  const int tension=80+(219-y)*96/199;
  stretchX_=std::clamp(tension*(128+x*64/319)/128,64,224);
  stretchY_=std::clamp(tension*(128-x*32/319)/128,64,224);
  prepare();
 }
 void pin(int x,int y){pins_[nextPin_]={uint16_t(x),uint16_t(y),true};prepare();}
 void shape(int px,int py){
  for(int i=0;i<modes;++i)rubShape_[i]=numericTable[px*4+i/4]*numericTable[1280+(py-20)*4+i%4];
 }
 void strike(int px,int py,float strength){
  for(int i=0;i<modes;++i){
   const float shape=numericTable[px*4+i/4]*numericTable[1280+(py-20)*4+i%4];
   auto& q=bank_[i];
   q.y=std::clamp(q.y+strength*shape,-.75f,.75f);
  }
 }
public:
 Engine(){select(0);}
 void panic(){for(auto& q:bank_)q.x=q.y=0;contact_=false;armed_=false;gesture_=0;lease_=refractory_=0;noise_=0x6d2b79f5u;}
 void select(unsigned scene){
  if(scene>=materials.size())return;
  panic();rub_=false;scene_=int(scene);prepared_=false;
  pins_={};nextPin_=0;stretchX_=stretchY_=128;
  for(int i=0;i<modes;++i){
   const unsigned offset=2080+(scene*modes+i)*3;
   auto& q=bank_[i];q.c=numericTable[offset];q.s=numericTable[offset+1];q.pickup=numericTable[offset+2];
   targetC_[i]=q.c;targetS_[i]=q.s;damping_[i]=1.f;
  }
 }
 // Only a confirmed release rearms after panic/lease/scene; invalid data is not a release.
 void touch(bool valid,bool down,int x,int y){
  if(!valid){contact_=false;armed_=false;gesture_=0;lease_=0;return;}
  if(!down){if(contact_&&gesture_==2)nextPin_=(nextPin_+1)%pins_.size();contact_=false;armed_=true;gesture_=0;lease_=0;return;}
  if(x<0||x>=width||y<0||y>=height){contact_=false;armed_=false;gesture_=0;lease_=0;return;}
  if(!armed_)return;
  if(y<20){
   const unsigned next=unsigned(x)*materials.size()/width;
   const bool rub=next==unsigned(scene_)&&!rub_;
   select(next);rub_=rub;return;
  }
  if(y>=height-20){panic();return;}
  lease_=rate/8;
  // One contact starts at an edge, then edits the whole surface until release.
  if(!contact_)gesture_=x<12?1u:(x>=308?2u:0u);
  if(gesture_){
   contact_=true;px_=x;py_=y;
   if(gesture_==1)stretch(x,y);else pin(x,y);
   return;
  }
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
  if(lease_&&!--lease_){contact_=false;armed_=false;gesture_=0;}
  if(refractory_)--refractory_;
  float sum=0;
  if(rub_&&contact_&&!gesture_){
   // Deterministic friction-like excitation, cached spatial coupling, bounded state.
   noise_^=noise_<<13;noise_^=noise_>>17;noise_^=noise_<<5;
   const float force=.0025f*(int(noise_&0xffffu)-32768)/32768.f;
   for(int i=0;i<modes;++i)bank_[i].y=std::clamp(bank_[i].y+force*rubShape_[i],-.75f,.75f);
  }
  for(int i=0;i<modes;++i){
   auto& q=bank_[i];
   if(prepared_){
    q.c+=(targetC_[i]-q.c)/256.f;q.s+=(targetS_[i]-q.s)/256.f;
    q.x*=damping_[i];q.y*=damping_[i];
   }
   const float x=q.c*q.x-q.s*q.y,y=q.s*q.x+q.c*q.y;
   q.x=std::fabs(x)<1e-18f?0:x;q.y=std::fabs(y)<1e-18f?0:y;
   sum+=q.x*q.pickup;
  }
  // Bound output independently of accumulated modal excitation; no allocation or I/O.
  return int16_t(std::clamp(sum*.16f,-.72f,.72f)*32767.f);
 }
 void render(int16_t* out,unsigned count){for(unsigned i=0;i<count;++i)out[i]=sample();}
 Snapshot snapshot()const{Snapshot s;for(int i=0;i<modes;++i)s.displacement[i]=bank_[i].x;s.pins=pins_;s.stretchX=stretchX_;s.stretchY=stretchY_;s.gesture=gesture_;s.px=px_;s.py=py_;s.scene=scene_;s.contact=contact_;s.rub=rub_;return s;}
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
    // Persistent preparation is visible even after excitation has decayed.
    if(x<12||x>=308)c=x<12?0x0555:0xd4a0;
    if((state_.stretchX!=128||state_.stretchY!=128)&&x>=12&&x<308){
     const int sx=std::max(12,40*128/state_.stretchX),sy=std::max(12,40*128/state_.stretchY);
     if(x%sx==0||(y-20)%sy==0)c|=0x2104;
    }
    for(const auto& p:state_.pins)if(p.active){
     const int dx=std::abs(x-int(p.x)),dy=std::abs(y-int(p.y));
     if((dx==0&&dy<=5)||(dy==0&&dx<=5)||(dx==3&&dy==3))c=0xffe0;
    }
    if(state_.contact&&std::abs(x-state_.px)+std::abs(y-state_.py)<6)c=state_.gesture==1?0x07ff:0xffff;}
   out[x]=c;
  }return true;
 }
};
}

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
