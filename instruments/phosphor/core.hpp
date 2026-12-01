#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <cstdlib>
namespace phosphor {
constexpr int W=80,H=50,rate=24000,step=800;
struct Scene { int swirl,zoom,decay,spread; uint8_t r,g,b; uint16_t hz; };
constexpr std::array<Scene,6> scenes{{
 {12,2,245,3,255,100,28,110},{-18,-3,249,2,64,210,255,147},
 {0,5,251,1,220,70,255,196},{28,0,239,5,84,255,130,98},
 {-32,3,247,4,255,220,64,131},{6,-5,253,2,140,150,255,165}}};
struct AudioControl {
 std::array<uint32_t,4> increment{};
 std::array<int,4> target{};
 uint32_t reset=0;
 bool muted=true;
};
inline int16_t render_sample(std::array<uint32_t,4>& phase,std::array<int,4>& amplitude,
                             const std::array<uint32_t,4>& increment,const std::array<int,4>& target,bool muted){
 if(muted)return 0;
 int sum=0;
 for(unsigned i=0;i<4;++i){
  int d=target[i]-amplitude[i];amplitude[i]+=d==0?0:(d>0?std::max(1,d/256):std::min(-1,d/256));
  phase[i]+=increment[i];int v=int(phase[i]>>16);int triangle=v<32768?v-16384:49151-v;
  sum+=triangle*amplitude[i]/16384;
 }
 return int16_t(sum);
}
// Single-owner engine: simulation and synthesis share a sample clock. A target
// adapter must isolate simulation/scan from the audio deadline before adoption.
class Engine {
 std::array<uint8_t,W*H> a_{},b_{},echo_{};
 // One packed wall bit per field cell; no framebuffer or per-agent allocation.
 std::array<uint8_t,(W*H+7)/8> walls_{};
 std::array<uint32_t,4> baseIncrement_{};
 unsigned wallCount_=0,paint_=0;
 bool resonant_=false;
 std::array<uint32_t,4> phase_{},increment_{};
 std::array<int,4> amplitude_{},target_{};
 uint32_t tick_=0,age_=0,reset_=0; int until_=step,scene_=0,x_=W/2,y_=H/2,dx_=0,dy_=0;
 bool held_=false,frozen_=false,muted_=true;
 static int clip(int x,int n){return std::max(0,std::min(n-1,x));}
 int get(int x,int y)const{return a_[clip(y,H)*W+clip(x,W)];}
 bool wall(int x,int y)const{const int i=clip(y,H)*W+clip(x,W);return (walls_[i/8]>>(i%8))&1u;}
 // Bounded nearest-cell ray reflection. Maximum scene displacement is twelve
 // cells; a wall returns the last unblocked sample instead of leaking through.
 int reflected(int x,int y,int sx,int sy)const{
  const int dx=sx-x,dy=sy-y,n=std::max(std::abs(dx),std::abs(dy));
  int px=x,py=y;
  for(int k=1;k<=n;++k){const int qx=x+dx*k/n,qy=y+dy*k/n;if(wall(qx,qy))return get(px,py);px=qx;py=qy;}
  return get(sx,sy);
 }
 void brush(int x,int y,bool erase){
  for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
   if(std::abs(dx)+std::abs(dy)>1||x+dx<0||x+dx>=W||y+dy<0||y+dy>=H)continue;
   const int i=(y+dy)*W+x+dx;const uint8_t bit=uint8_t(1u<<(i%8));const bool was=(walls_[i/8]&bit)!=0;
   if(erase){if(was){walls_[i/8]&=uint8_t(~bit);--wallCount_;}}
   else if(!was){walls_[i/8]|=bit;++wallCount_;a_[i]=b_[i]=echo_[i]=0;}
  }
 }
 void boundary(int x,int y,int nx,int ny,bool erase){
  const int dx=nx-x,dy=ny-y,n=std::max(std::abs(dx),std::abs(dy));
  brush(x,y,erase);for(int k=1;k<=n;++k)brush(x+dx*k/n,y+dy*k/n,erase);
  resonant_=true;
 }
 void inject(int x,int y,int radius){
  for(int j=-radius;j<=radius;++j)for(int i=-radius;i<=radius;++i){
   int d=i*i+j*j;if(d>radius*radius||x+i<0||x+i>=W||y+j<0||y+j>=H)continue;
   if(resonant_&&wall(x+i,y+j))continue;
   auto &v=a_[(y+j)*W+x+i];v=uint8_t(std::min(255,int(v)+std::max(0,150-9*d)));
  }
 }
 void evolve(){
  if(held_ && ++age_>=5)held_=false; // 167 ms contact lease, renewed by move
  if(!frozen_){
   const auto s=scenes[scene_];
   for(int y=0;y<H;++y)for(int x=0;x<W;++x){
    int u=x-W/2,v=y-H/2;
    int sx=x+(s.swirl*v+s.zoom*u)/128;
    int sy=y+(-s.swirl*u+s.zoom*v)/128;
    const int id=y*W+x;
    if(resonant_&&wall(x,y)){b_[id]=echo_[id]=0;continue;}
    const int c=resonant_?reflected(x,y,sx,sy):get(sx,sy);
    const int n=resonant_?reflected(x,y,sx-1,sy)+reflected(x,y,sx+1,sy)+reflected(x,y,sx,sy-1)+reflected(x,y,sx,sy+1):get(sx-1,sy)+get(sx+1,sy)+get(sx,sy-1)+get(sx,sy+1);
    int value=((c*(16-2*s.spread)+n*s.spread/2)*s.decay)/(16*256);
    if(resonant_){
     constexpr int echoStrength[6]={48,-32,64,-64,96,120};
     const int strength=echoStrength[scene_];
     value+=(int(echo_[id])-value)*strength/256;
     echo_[id]=a_[id];
    }
    b_[id]=uint8_t(std::clamp(value,0,255));
   }
   a_.swap(b_);
   if(held_&&!paint_)inject(x_,y_,2+std::min(4,(std::abs(dx_)+std::abs(dy_))/2));
  }
  std::array<int,4> sums{};
  for(int y=0;y<H;++y)for(int x=0;x<W;++x)sums[(y>=H/2)*2+(x>=W/2)]+=a_[y*W+x];
  if(resonant_){
   std::array<int,4> edges{},motion{};
   for(int y=0;y<H;++y)for(int x=0;x<W;++x){
    const int i=y*W+x,q=(y>=H/2)*2+(x>=W/2),v=a_[i];
    edges[q]+=std::abs(v-get(x+1,y))+std::abs(v-get(x,y+1));
    motion[q]+=std::abs(v-int(echo_[i]));
   }
   for(int i=0;i<4;++i){
    target_[i]=muted_?0:std::min(2048,sums[i]/24+edges[i]/40+motion[i]/16);
    const int bend=std::clamp((edges[i]-motion[i])/1024,-24,24);
    increment_[i]=uint32_t(int64_t(baseIncrement_[i])+int64_t(baseIncrement_[i])*bend/256);
   }
  }else for(int i=0;i<4;++i)target_[i]=muted_?0:std::min(2048,sums[i]/16);
  ++tick_;
 }
public:
 void panic(){++reset_;muted_=true;held_=false;paint_=0;amplitude_.fill(0);target_.fill(0);}
 void select(int s){
  if(s<0||s>=6)return;
  constexpr unsigned ratios[6][4]={{2,3,4,5},{2,4,6,9},{2,3,5,7},{2,2,3,6},{2,5,7,8},{2,3,4,8}};
  for(int i=0;i<4;++i)increment_[i]=uint32_t((uint64_t(scenes[s].hz)*ratios[s][i]*(uint64_t(1)<<31))/rate);
  baseIncrement_=increment_;
  scene_=s;muted_=false;frozen_=false;held_=false;
 }
 void clear(){++reset_;a_.fill(0);b_.fill(0);echo_.fill(0);walls_.fill(0);wallCount_=paint_=0;resonant_=false;increment_=baseIncrement_;amplitude_.fill(0);target_.fill(0);}
 void up(){held_=false;paint_=0;}
 void touch(int x,int y,bool down){
  if(x<0||x>=320||y<0||y>=240){panic();return;}
  if(x>=240&&y>=220){panic();return;}
  if(down){held_=false;if(y<20){select(x*6/320);return;}if(y>=220){if(x<120)frozen_=!frozen_;else clear();return;}if(muted_)return;paint_=x<12?1u:(x>=308?2u:0u);}
  else if(!held_)return;
  if(y<20||y>=220){held_=false;return;}
  int nx=x/4,ny=(y-20)/4;
  if(paint_){boundary(down?nx:x_,down?ny:y_,nx,ny,paint_==2);x_=nx;y_=ny;held_=true;age_=0;return;}
  dx_=down?0:nx-x_;dy_=down?0:ny-y_;x_=nx;y_=ny;held_=true;age_=0;
  if(!frozen_)inject(x_,y_,2+std::min(4,(std::abs(dx_)+std::abs(dy_))/2));
 }
 int16_t sample(){
  if(--until_==0){evolve();until_=step;}
  return render_sample(phase_,amplitude_,increment_,target_,muted_);
 }
 // Separate-owner adapter uses only these methods on the visual thread.
 void visual_step(){evolve();}
 AudioControl audio_control()const{return {increment_,target_,reset_,muted_};}
 bool held()const{return held_;} bool muted()const{return muted_;} bool frozen()const{return frozen_;}
 uint32_t ticks()const{return tick_;}
 const auto& field()const{return a_;}
 const auto& echo()const{return echo_;}
 const auto& walls()const{return walls_;}
 unsigned wall_count()const{return wallCount_;}
 unsigned paint_mode()const{return paint_;}
 bool resonant()const{return resonant_;}
 void row(int y,uint16_t* out)const{
  if(y<0||y>=240||!out)return;
  auto s=scenes[scene_];
  for(int x=0;x<320;++x){
   if(y<20){out[x]=x*6/320==scene_?0xffff:0x2945;continue;}
   if(y>=220){out[x]=x>=240?(muted_?0xf800:0x7800):x<120?(frozen_?0x07ff:0x2945):0x39e7;continue;}
   const int ix=x/4,iy=(y-20)/4,id=iy*W+ix;
   unsigned v=a_[id];
   if(x<12||x>=308){out[x]=x<12?0x07bf:0xfba0;continue;}
   if(resonant_&&wall(ix,iy)){out[x]=0xbfff;continue;}
   unsigned r=v*s.r/255,g=v*s.g/255,b=v*s.b/255;
   if(resonant_){const int d=int(v)-int(echo_[id]);r=std::min(255u,r+unsigned(std::max(0,d))/2);b=std::min(255u,b+unsigned(std::max(0,-d))/2);}
   out[x]=uint16_t((r>>3)<<11|(g>>2)<<5|(b>>3));
  }
 }
};
}
