#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include "wave_table.hpp"
namespace glyph {
constexpr int width=320,height=240,fieldTop=20,fieldBottom=220,rate=24000;
constexpr unsigned voices=4,capacity=64;
struct Scene {const char* name;unsigned base,speed;bool lab;};
inline constexpr std::array<Scene,6> scenes{{
 {"Orbits",110,70,false},{"Crossing",98,92,false},{"Braids",130,55,false},
 {"Sigils",82,76,false},{"Rain",147,100,false},{"Palimpsest",65,68,true}
}};
enum class Tool:uint8_t {Draw,Warp,Erase};
struct Point {int16_t x=0,y=0;};
struct Stroke {std::array<Point,capacity> points{};uint8_t count=0;bool closed=false;};
struct Cursor {Point point{};uint16_t energy=0;uint8_t bend=0;};
struct Encounter {Point point{};uint8_t age=0;};
struct Snapshot {
 std::array<Stroke,voices> strokes{};
 std::array<Cursor,voices> cursors{};
 std::array<Encounter,6> encounters{};
 std::array<std::array<Point,8>,voices> trails{};
 uint32_t ticks=0;uint8_t scene=0,selected=0;Tool tool=Tool::Draw;
 Point touch{};bool contact=false,running=false,drawing=false;
};
class Engine {
 std::array<Stroke,voices> strokes_{};
 struct Voice {
  uint32_t phase=0,increment=0,target=0,progress=0;
  int32_t amplitude=0,goal=0;unsigned index=0;
  uint16_t energy=0;uint8_t bend=0;bool forward=true;
 };
 std::array<Voice,voices> voices_{};
 std::array<Cursor,voices> cursors_{};
 std::array<Encounter,6> encounters_{};
 std::array<std::array<Point,8>,voices> trails_{};
 unsigned scene_=0,edit_=0,vertex_=0,next_=0,quantum_=0,lease_=0,contacts_=0;
 uint32_t ticks_=0,seed_=1;Tool tool_=Tool::Draw;
 Point touch_{};bool down_=false,armed_=true,running_=false,drawing_=false;
 static int distance(Point a,Point b){return std::abs(int(a.x)-b.x)+std::abs(int(a.y)-b.y);}
 static unsigned length(Point a,Point b){
  const unsigned x=unsigned(std::abs(int(a.x)-b.x)),y=unsigned(std::abs(int(a.y)-b.y));
  return std::max(256u,std::max(x,y)*256u+std::min(x,y)*96u);
 }
 static Point bounded(int x,int y){return {int16_t(std::clamp(x,0,319)),int16_t(std::clamp(y,20,219))};}
 uint32_t random(){seed_^=seed_<<13;seed_^=seed_>>17;seed_^=seed_<<5;return seed_;}
 void put(unsigned lane,int x,int y){
  auto& s=strokes_[lane];if(s.count<capacity)s.points[s.count++]=bounded(x,y);
 }
 void append(Point point){
  auto& s=strokes_[edit_];
  if(s.count&&distance(s.points[s.count-1],point)<4)return;
  if(s.count==capacity){for(unsigned i=0;i<capacity/2;++i)s.points[i]=s.points[i*2];s.count=capacity/2;}
  s.points[s.count++]=point;
 }
 void finishStroke(){
  if(!drawing_)return;
  auto& s=strokes_[edit_];
  if(s.count==1){
   const auto p=s.points[0];s.count=0;
   constexpr int dx[8]={12,8,0,-8,-12,-8,0,8},dy[8]={0,8,12,8,0,-8,-12,-8};
   for(unsigned i=0;i<8;++i)put(edit_,p.x+dx[i],p.y+dy[i]);
   s.closed=true;
  }else if(s.count>3&&distance(s.points[0],s.points[s.count-1])<18)s.closed=true;
  auto& v=voices_[edit_];v.index=0;v.progress=0;v.forward=true;v.energy=5000;
  drawing_=false;
 }
 void nearest(Point p){
  int best=1000000;
  for(unsigned i=0;i<voices;++i)for(unsigned j=0;j<strokes_[i].count;++j){
   const int d=distance(p,strokes_[i].points[j]);if(d<best){best=d;edit_=i;vertex_=j;}
  }
 }
 unsigned nextPoint(const Stroke& s,const Voice& v)const{
  if(v.forward)return v.index+1<s.count?v.index+1:(s.closed?0:v.index-1);
  return v.index? v.index-1:(s.closed?s.count-1:1);
 }
 void geometryTick(){
  ++ticks_;
  for(auto& e:encounters_)if(e.age)--e.age;
  if(scenes[scene_].lab&&ticks_%500==0&&!drawing_){
   for(unsigned lane=0;lane<voices;++lane){
    auto& s=strokes_[lane];if(!s.count)continue;
    const unsigned p=random()%s.count;const int dx=int(random()%7)-3;const int dy=int(random()%7)-3;
    s.points[p]=bounded(s.points[p].x+dx,s.points[p].y+dy);
   }
  }
  for(unsigned lane=0;lane<voices;++lane){
   auto& v=voices_[lane];const auto& s=strokes_[lane];
   if(s.count<2||(drawing_&&lane==edit_)){v.goal=0;continue;}
   if(v.index>=s.count){v.index=0;v.progress=0;v.forward=true;}
   if(!s.closed&&v.index==0)v.forward=true;
   if(!s.closed&&v.index+1==s.count)v.forward=false;
   unsigned next=nextPoint(s,v);Point a=s.points[v.index],b=s.points[next];unsigned len=length(a,b);
   const unsigned speed=(scenes[scene_].speed+lane*7)*256/250;
   v.progress=std::min(v.progress+speed,len+255u);
   if(v.progress>=len){
    v.progress-=len;const Point previous=a;v.index=next;
    if(!s.closed&&v.index==0)v.forward=true;
    if(!s.closed&&v.index+1==s.count)v.forward=false;
    next=nextPoint(s,v);a=s.points[v.index];b=s.points[next];len=length(a,b);
    const int ax=a.x-previous.x,ay=a.y-previous.y,bx=b.x-a.x,by=b.y-a.y;
    const unsigned cross=unsigned(std::abs(ax*by-ay*bx));
    const unsigned denom=unsigned((std::abs(ax)+std::abs(ay))*(std::abs(bx)+std::abs(by))+1);
    v.bend=uint8_t(std::min(255u,cross*255u/denom));
    v.energy=uint16_t(std::min(6000u,1800u+unsigned(v.bend)*16));
   }
   const Point p=bounded(a.x+int(int64_t(b.x-a.x)*v.progress/len),a.y+int(int64_t(b.y-a.y)*v.progress/len));
   cursors_[lane]={p,v.energy,v.bend};
   if(ticks_%10==0){auto& history=trails_[lane];for(unsigned i=7;i>0;--i)history[i]=history[i-1];history[0]=p;}
   constexpr unsigned scale[7]={256,288,320,342,384,432,480};
   const unsigned degree=unsigned(std::clamp((219-int(p.y))*14/200,0,13));
   const unsigned hz=scenes[scene_].base*scale[degree%7]/256*(1u<<(degree/7))+unsigned(std::abs(b.x-a.x))/12;
   v.target=uint32_t((uint64_t(hz)<<32)/rate);
   v.goal=running_?std::min(6000,900+int(v.energy)):0;
   v.energy=uint16_t(v.energy-v.energy/24-(v.energy?1:0));
  }
  unsigned nowContacts=0,pair=0;
  for(unsigned i=0;i<voices;++i)for(unsigned j=i+1;j<voices;++j,++pair){
   if(strokes_[i].count<2||strokes_[j].count<2||(drawing_&&(i==edit_||j==edit_)))continue;
   const int dx=cursors_[i].point.x-cursors_[j].point.x,dy=cursors_[i].point.y-cursors_[j].point.y;
   if(dx*dx+dy*dy>=100)continue;
   nowContacts|=1u<<pair;
   if(!(contacts_&(1u<<pair))){voices_[i].energy=voices_[j].energy=6000;encounters_[pair]={{int16_t((cursors_[i].point.x+cursors_[j].point.x)/2),int16_t((cursors_[i].point.y+cursors_[j].point.y)/2)},60};}
  }
  contacts_=nowContacts;
 }
 static int sine(uint32_t phase){
  const auto i=phase>>24,frac=(phase>>8)&65535u;
  return int(wave[i])+int(int64_t(int(wave[i+1])-int(wave[i]))*frac/65536);
 }
public:
 Engine(){reset();}
 void reset(unsigned scene=0,uint32_t seed=1){
  scene_=scene<scenes.size()?scene:0;seed_=seed?seed:1;strokes_={};voices_={};cursors_={};encounters_={};trails_={};
  edit_=vertex_=next_=quantum_=lease_=contacts_=0;ticks_=0;tool_=Tool::Draw;down_=false;armed_=true;running_=false;drawing_=false;touch_={160,120};
  for(unsigned lane=0;lane<voices;++lane){
   auto& s=strokes_[lane];
   if(scene_==0||scene_==5){
    const int cx=(lane%2?230:85),cy=(lane/2?162:82),r=scene_==5?37+int(lane)*4:34+int(lane)*3;
    for(unsigned n=0;n<32;++n)put(lane,cx+int(wave[(n*8+64)%256])*r/32768,cy+int(wave[n*8])*r/32768);
    s.closed=true;
   }else if(scene_==1){
    for(unsigned n=0;n<32;++n){
     const int a=int(wave[(n*8+lane*32)%256]);
     if(lane<2)put(lane,lane?300-int(n)*9:20+int(n)*9,120+a*70/32768);
     else put(lane,160+a*100/32768,lane==2?30+int(n)*6:215-int(n)*6);
    }
   }else if(scene_==2){
    for(unsigned n=0;n<32;++n)put(lane,20+int(n)*9,64+int(lane)*35+int(wave[(n*16+lane*32)%256])*25/32768);
   }else if(scene_==3){
    const int cx=lane<2?(lane?235:85):160,cy=120;
    const unsigned count=lane==3?4:10;
    for(unsigned n=0;n<count;++n){
     const unsigned angle=n*256/count;const int r=lane==3?85:(n%2?24:64);
     put(lane,cx+int(wave[(angle+64)%256])*r/32768,cy+int(wave[angle])*r/32768);
    }
    s.closed=true;
   }else{
    for(unsigned n=0;n<16;++n)put(lane,45+int(lane)*75+(int((n+lane)%3)-1)*14,30+int(n)*12);
   }
   cursors_[lane].point=s.points[0];trails_[lane].fill(s.points[0]);
  }
 }
 void select(unsigned scene){if(scene>=scenes.size())return;reset(scene,0x7f4a7c15u+scene);armed_=false;}
 void panic(){
  if(drawing_)strokes_[edit_].count=0;
  drawing_=false;running_=false;down_=false;armed_=false;lease_=0;
  for(auto& v:voices_)v.amplitude=v.goal=v.energy=0;
 }
 void touch(bool valid,bool down,int x,int y){
  if(!valid){panic();return;}
  if(!down){finishStroke();down_=false;armed_=true;lease_=0;return;}
  if(x<0||x>=width||y<0||y>=height){panic();return;}
  if(y>=fieldBottom&&x>=240){panic();return;}
  if(!armed_)return;
  const bool fresh=!down_;
  if(fresh&&y<fieldTop){select(unsigned(x)*scenes.size()/width);return;}
  if(fresh&&y>=fieldBottom){tool_=Tool(std::min(2,x/80));down_=false;lease_=0;return;}
  if(y<fieldTop||y>=fieldBottom)return;
  const Point point=bounded(x,y);lease_=rate/8;
  if(fresh){
   if(tool_==Tool::Draw){
    edit_=next_;next_=(next_+1)%voices;strokes_[edit_]={};voices_[edit_].goal=0;drawing_=true;append(point);
   }else{
    nearest(point);
    if(tool_==Tool::Erase){strokes_[edit_]={};voices_[edit_].goal=0;}
   }
  }else if(tool_==Tool::Draw&&drawing_)append(point);
  else if(tool_==Tool::Warp&&strokes_[edit_].count){
   auto& s=strokes_[edit_];const int dx=x-touch_.x,dy=y-touch_.y;
   for(unsigned i=0;i<s.count;++i){
    const unsigned d=i>vertex_?i-vertex_:vertex_-i;
    const unsigned cyclic=s.closed?std::min(d,unsigned(s.count)-d):d;
    if(cyclic<=2)s.points[i]=bounded(s.points[i].x+dx/int(cyclic+1),s.points[i].y+dy/int(cyclic+1));
   }
  }
  touch_=point;down_=true;running_=true;
 }
 int16_t sample(){
  if(lease_&&!--lease_)panic();
  if(++quantum_==96){quantum_=0;geometryTick();}
  int32_t sum=0;
  for(auto& v:voices_){
   v.increment=uint32_t(int64_t(v.increment)+(int64_t(v.target)-v.increment)/128);
   if(v.goal==0&&v.amplitude>0)v.amplitude-=std::max(1,v.amplitude/64);
   else v.amplitude+=(v.goal-v.amplitude)/64;
   if(!running_)v.amplitude=0;
   v.phase+=v.increment;
   const int body=(sine(v.phase)*(768-int(v.bend))+sine(v.phase*2u)*int(v.bend))/768;
   sum+=int32_t(int64_t(body)*v.amplitude/32768);
  }
  return int16_t(std::clamp(sum,-26000,26000));
 }
 void render(int16_t* out,size_t count){if(!out)return;for(size_t i=0;i<count;++i)out[i]=sample();}
 Snapshot snapshot()const{
  Snapshot s;s.strokes=strokes_;s.cursors=cursors_;s.encounters=encounters_;s.trails=trails_;s.ticks=ticks_;s.scene=uint8_t(scene_);s.selected=uint8_t(edit_);s.tool=tool_;s.touch=touch_;s.contact=down_;s.running=running_;s.drawing=drawing_;return s;
 }
 bool invariant()const{
  if(scene_>=scenes.size()||edit_>=voices||next_>=voices||quantum_>=96)return false;
  for(const auto& s:strokes_){
   if(s.count>capacity)return false;
   for(unsigned i=0;i<s.count;++i)if(s.points[i].x<0||s.points[i].x>=width||s.points[i].y<fieldTop||s.points[i].y>=fieldBottom)return false;
  }
  for(const auto& v:voices_)if(v.energy>6000||v.amplitude<0||v.amplitude>6000)return false;
  return true;
 }
};
static_assert(sizeof(Engine)<4096,"GLYPH core must fit 4 KB; bounded geometry, no framebuffer");
class Panel {
 Snapshot s_{};
 static constexpr std::array<uint16_t,4> colors{{0x07ff,0xf81f,0xffe0,0x87f0}};
 static void pixel(uint16_t* out,int x,uint16_t c){if(x>=0&&x<width)out[x]=c;}
 void segment(uint16_t* out,int y,Point a,Point b,uint16_t color)const{
  // Clip the continuous segment to this pixel row's one-pixel stroke band.
  // A shallow line covers a span of x, not one sample at the row centre.
  if(a.y>b.y)std::swap(a,b);
  if(y<int(a.y)-1||y>int(b.y)+1)return;
  int first=0,last=0;
  if(a.y==b.y){first=std::min(a.x,b.x);last=std::max(a.x,b.x);}
  else {
   const int dy=b.y-a.y,dx=b.x-a.x;
   const int low=std::max(int(a.y),y-1),high=std::min(int(b.y),y+1);
   const int lo=int(a.x)*dy+dx*(low-a.y),hi=int(a.x)*dy+dx*(high-a.y);
   // Engine points are nonnegative; these interpolated numerators are too.
   first=std::min(lo,hi)/dy;last=(std::max(lo,hi)+dy-1)/dy;
  }
  first=std::max(0,first-1);last=std::min(width-1,last+1);
  for(int x=first;x<=last;++x)out[x]=color;
 }
public:
 void capture(const Snapshot& s){s_=s;}
 bool row(int y,uint16_t* out)const{
  if(!out||y<0||y>=height)return false;
  for(int x=0;x<width;++x)out[x]=((x%32==0||y%24==0)?0x1083:0x0842);
  if(y<fieldTop){
   constexpr uint8_t digits[6][7]={{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{14,16,16,30,17,17,14}};
   for(int x=0;x<width;++x){
    const unsigned scene=unsigned(x)*scenes.size()/width;out[x]=scene==s_.scene?0xffff:0x2104;
    const int dx=x-int(scene*width/scenes.size())-24,dy=y-6;
    if(dx>=0&&dx<5&&dy>=0&&dy<7&&(digits[scene][dy]&(16u>>dx)))out[x]=scene==s_.scene?0:0xffe0;
    if(x%53<2)out[x]=0;
   }
   return true;
  }
  if(y>=fieldBottom){
   for(int x=0;x<width;++x){
    const int zone=x/80,dx=x%80-40,dy=y-230;out[x]=zone==3?0xa000:(zone==int(s_.tool)?0x07ff:0x2104);
    const bool mark=zone==0?std::abs(dx+dy)<2&&std::abs(dx)<7:(zone==1?(std::abs(dx)==5&&std::abs(dy)<5):(zone==2?dx*dx+dy*dy<20:std::abs(dx)==std::abs(dy)&&std::abs(dx)<6));
    if(mark)out[x]=0xffff;
    if(x%80<2)out[x]=0;
   }
   return true;
  }
  for(unsigned lane=0;lane<voices;++lane){
   const auto& stroke=s_.strokes[lane];const auto color=colors[lane];
   for(unsigned i=1;i<stroke.count;++i)segment(out,y,stroke.points[i-1],stroke.points[i],color);
   if(stroke.closed&&stroke.count>2)segment(out,y,stroke.points[stroke.count-1],stroke.points[0],color);
   if(stroke.count<2)continue;
   for(unsigned i=0;i<8;++i){const auto p=s_.trails[lane][i];if(std::abs(y-p.y)<=1)pixel(out,p.x,color);}
   const auto c=s_.cursors[lane];const int dy=y-c.point.y;
   if(std::abs(dy)<=4)for(int dx=-4;dx<=4;++dx)if(dx*dx+dy*dy<=16)pixel(out,c.point.x+dx,0xffff);
   if(lane==s_.selected)for(unsigned i=0;i<stroke.count;i+=4){const auto p=stroke.points[i];if(std::abs(y-p.y)<=1){pixel(out,p.x-1,0xffff);pixel(out,p.x,0xffff);pixel(out,p.x+1,0xffff);}}
  }
  for(const auto& e:s_.encounters)if(e.age){
   const int radius=4+(60-e.age)/5,dy=y-e.point.y;
   if(std::abs(dy)<=radius)for(int dx=-radius;dx<=radius;++dx){
    const int d=dx*dx+dy*dy;if(d>=radius*radius-radius&&d<=radius*radius+radius)pixel(out,e.point.x+dx,0xffff);
   }
  }
  if(s_.contact){const int dy=y-s_.touch.y;if(std::abs(dy)<=6)for(int dx=-6;dx<=6;++dx)if((dx==0||dy==0)&&dx*dx+dy*dy<40)pixel(out,s_.touch.x+dx,0xffff);}
  if(!s_.running&&y==fieldTop)for(int x=0;x<width;++x)out[x]=0xf800;
  return true;
 }
};
}
