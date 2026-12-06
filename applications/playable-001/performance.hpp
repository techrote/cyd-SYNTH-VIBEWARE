#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
namespace performance {
struct Settings {
 unsigned volume=100, mode=0, wet=35, feedback=35;
 bool valid() const {return volume<=100&&mode<=3&&wet<=100&&feedback<=60;}
};
class Mix {
 static constexpr unsigned size=8192, mask=size-1;
 std::array<int16_t,size> left{},right{};
 unsigned cursor=0, active=0;
 int gain=32768, amount=0, regen=0;
 static int target(unsigned percent){return int(percent*32768u/100u);}
 static int approach(int from,int to,int step){return from+std::clamp(to-from,-step,step);}
 static int16_t clip(int v){return int16_t(std::clamp(v,-32768,32767));}
 static int scale(int v,int q){return (v*q)/32768;}
 void clear(){left.fill(0);right.fill(0);cursor=0;}
public:
 Settings settings{};
 bool set(Settings s){if(!s.valid())return false;settings=s;return true;}
 void reset(){clear();active=settings.mode;amount=0;regen=0;}
 void process(int16_t x,int16_t* out){
  gain=approach(gain,target(settings.volume),128);
  amount=approach(amount,active==settings.mode&&active?target(settings.wet):0,96);
  if(active!=settings.mode&&!amount){clear();active=settings.mode;regen=0;}
  if(!active){out[0]=out[1]=clip(scale(x,gain));return;}
  regen=approach(regen,active==1?0:target(settings.feedback),96);
  const unsigned dl=active==1?73u:active==2?2880u:1723u;
  const unsigned dr=active==1?137u:active==2?4320u:2539u;
  const int l=left[(cursor+size-dl)&mask],r=right[(cursor+size-dr)&mask];
  left[cursor]=clip((int(x)*(32768-regen)+r*regen)/32768);right[cursor]=clip((int(x)*(32768-regen)+l*regen)/32768);
  cursor=(cursor+1)&mask;
  out[0]=clip(scale((int(x)*(32768-amount)+l*amount)/32768,gain));
  out[1]=clip(scale((int(x)*(32768-amount)+r*amount)/32768,gain));
 }
};

struct GesturePoint { uint8_t wet=0, feedback=0; };
class Gesture {
public:
 static constexpr unsigned capacity=256, stride=4;
 enum State : unsigned { idle=0, recording=1, playing=2 };
private:
 std::array<GesturePoint,capacity> points{};
 unsigned length_=0,pos_=0,phase_=0,state_=idle,next_sync_=0,recorded_sync_=0,target_=capacity,recorded_bpm_=120;
 static unsigned lerp(unsigned a,unsigned b,unsigned phase){return (a*(stride-phase)+b*phase)/stride;}
 static unsigned beats_for(unsigned sync){return sync==1?1u:sync==2?2u:sync==3?4u:0u;}
 void capture(const Settings& s){
  if(length_<capacity)points[length_++]={uint8_t(s.wet),uint8_t(s.feedback)};
  if(length_>=target_||length_==capacity)finish();
 }
public:
 unsigned state()const{return state_;}
 unsigned length()const{return length_;}
 unsigned position()const{return pos_;}
 unsigned phase()const{return phase_;}
 unsigned sync_mode()const{return next_sync_;}
 unsigned sync_beats()const{return beats_for(next_sync_);}
 unsigned recorded_sync_mode()const{return recorded_sync_;}
 unsigned recorded_sync_beats()const{return beats_for(recorded_sync_);}
 unsigned recorded_bpm()const{return recorded_bpm_;}
 unsigned target()const{return target_;}
 const GesturePoint& point(unsigned i)const{return points[std::min(i,length_?length_-1:0u)];}
 bool recorded()const{return length_>1;}
 void cycle_sync(){if(state_==idle)next_sync_=(next_sync_+1)%4;}
 void record(const Settings& s,unsigned bpm=120){
  length_=pos_=phase_=0;state_=recording;recorded_sync_=next_sync_;recorded_bpm_=std::clamp(bpm,60u,240u);
  const unsigned beats=recorded_sync_beats();
  if(beats){const uint64_t num=uint64_t(24000u)*60u*beats,den=uint64_t(recorded_bpm_)*128u*stride;target_=std::min(capacity,unsigned((num+den-1)/den));}
  else target_=capacity;
  capture(s);
 }
 void finish(){if(state_!=recording)return;state_=recorded()?playing:idle;pos_=phase_=0;}
 void toggle_play(){
  if(state_==recording){finish();return;}
  if(state_==playing){state_=idle;return;}
  if(recorded()){state_=playing;pos_=phase_=0;}
 }
 void clear(){state_=idle;length_=pos_=phase_=0;recorded_sync_=0;target_=capacity;recorded_bpm_=120;}
 void stop(){state_=idle;pos_=phase_=0;}
 void manual(){if(state_==playing)stop();}
 void tick(Settings& s){
  if(state_==recording){
   if(++phase_>=stride){phase_=0;capture(s);}
   return;
  }
  if(state_!=playing||!recorded())return;
  const unsigned next=(pos_+1)%length_;
  s.wet=lerp(points[pos_].wet,points[next].wet,phase_);
  s.feedback=lerp(points[pos_].feedback,points[next].feedback,phase_);
  if(++phase_>=stride){phase_=0;pos_=next;}
 }
};
struct SceneSnapshot {
 uint8_t volume=100, mode=0, wet=35, feedback=35, tone=55, valid=0;
};
class Scenes {
 std::array<SceneSnapshot,4> slots{};
 unsigned a_=0,b_=1,morph_=0;
 static unsigned blend(unsigned a,unsigned b,unsigned n){return (a*(100u-n)+b*n+50u)/100u;}
public:
 unsigned valid_mask()const{unsigned m=0;for(unsigned i=0;i<slots.size();++i)if(slots[i].valid)m|=1u<<i;return m;}
 unsigned a()const{return a_;}
 unsigned b()const{return b_;}
 unsigned morph()const{return morph_;}
 const SceneSnapshot& slot(unsigned i)const{return slots[std::min(i,3u)];}
 void capture(unsigned i,const Settings& s,unsigned tone){if(i>=4)return;slots[i]={uint8_t(s.volume),uint8_t(s.mode),uint8_t(s.wet),uint8_t(s.feedback),uint8_t(std::min(tone,100u)),1};}
 bool select_a(unsigned i){if(i>=4||!slots[i].valid)return false;a_=i;return true;}
 bool select_b(unsigned i){if(i>=4||!slots[i].valid)return false;b_=i;return true;}
 bool apply(Settings& out,unsigned& tone,unsigned n){
  if(!slots[a_].valid||!slots[b_].valid)return false;
  morph_=std::min(n,100u);const auto& x=slots[a_];const auto& y=slots[b_];
  out.volume=blend(x.volume,y.volume,morph_);out.mode=morph_<50?x.mode:y.mode;
  out.wet=blend(x.wet,y.wet,morph_);out.feedback=blend(x.feedback,y.feedback,morph_);tone=blend(x.tone,y.tone,morph_);return true;
 }
};
// Compact 5x7 glyphs, LSB at top. Rasterization is allocation-free.
inline const uint8_t* glyph(char c){
 static constexpr uint8_t blank[5]={};
 static constexpr uint8_t alphabet[][5]={{0x7e,9,9,9,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},{0x3e,0x41,0x49,0x49,0x7a},{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},{0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},{0x7f,2,0x0c,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},{0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7f,1,1},{0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},{0x7f,0x20,0x18,0x20,0x7f},{0x63,0x14,8,0x14,0x63},{3,4,0x78,4,3},{0x61,0x51,0x49,0x45,0x43}};
 static constexpr uint8_t digits[][5]={{0x3e,0x51,0x49,0x45,0x3e},{0,0x42,0x7f,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3c,0x4a,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1e}};
 return c>='A'&&c<='Z'?alphabet[unsigned(c-'A')]:c>='0'&&c<='9'?digits[unsigned(c-'0')]:blank;
}
inline void label(uint16_t* row,unsigned y,unsigned x,unsigned top,const char* s,uint16_t ink,unsigned scale=1,unsigned vertical=0){
 if(!vertical)vertical=scale;
 if(y<top||y>=top+7*vertical)return;
 for(;*s&&x+5*scale<=320;++s,x+=6*scale){const auto* g=glyph(*s);for(unsigned k=0;k<5*scale;++k)if(g[k/scale]&(1u<<((y-top)/vertical)))row[x+k]=ink;}
}
inline void value(uint16_t* row,unsigned y,unsigned x,unsigned top,unsigned n,uint16_t ink){
 const char s[]={char('0'+n/100),char('0'+n/10%10),char('0'+n%10),0};
 label(row,y,x,top,s+(n<100?1:0)+(n<10?1:0),ink);
}
inline void bar(uint16_t* row,unsigned y,unsigned top,const char* title,unsigned n,unsigned maximum,uint16_t ink){
 label(row,y,14,top,title,0xce59);value(row,y,282,top,n,0xffff);
 if(y>=top+12&&y<top+30){unsigned end=14+292*n/maximum;for(unsigned x=14;x<306;++x)row[x]=x<end?ink:0x2945;
 if(end>=14&&end<306)row[end]=0xffff;}
}
inline void deck(uint16_t* row,unsigned y,const Settings& s,unsigned slot){
 std::fill_n(row,320,uint16_t(0x0862));
 label(row,y,14,33,"PERFORMANCE MIX",0xffff,2);
 static constexpr const char* names[]={"DRY","WIDE","ECHO","SPACE"};
 for(unsigned i=0;i<4;++i){unsigned x0=12+i*75; if(y>=55&&y<83)std::fill(row+x0,row+x0+71,uint16_t(i==s.mode?0x3aab:0x18c5));label(row,y,x0+8,64,names[i],i==s.mode?0xffff:0xce59);}
 bar(row,y,94,"MASTER LEVEL",s.volume,100,0x67df);
 bar(row,y,139,"EFFECT MIX",s.wet,100,0xb61f);
 bar(row,y,184,"FEEDBACK",s.feedback,60,0xf986);
 if(y>=218){
  if(y<240)std::fill_n(row,320,uint16_t(0x1082));
  for(unsigned i=0;i<4;++i){unsigned a=i*40;std::fill(row+a+1,row+a+39,uint16_t(i==slot?0x3aab:0x18c5));const char n[]={char('1'+i),0};label(row,y,a+17,225,n,i==slot?0xffff:0xce59);}
  std::fill(row+161,row+239,uint16_t(0x2945));std::fill(row+241,row+319,uint16_t(0x2945));label(row,y,183,225,"SAVE",0xffff);label(row,y,263,225,"LOAD",0xffff);
 }
}

inline void scene_deck(uint16_t* row,unsigned y,const Scenes& scenes,const Settings& mix,unsigned tone){
 std::fill_n(row,320,uint16_t(0x0862));
 label(row,y,14,33,"LIVE SCENES",0xffff,2);
 const unsigned valid=scenes.valid_mask();
 static constexpr const char* rows[]={"CAP","A","B"};
 const unsigned tops[]={58,101,144};
 for(unsigned r=0;r<3;++r){
  label(row,y,8,tops[r]+9,rows[r],0xce59);
  for(unsigned i=0;i<4;++i){const unsigned x0=46+i*67;bool selected=(r==1&&scenes.a()==i)||(r==2&&scenes.b()==i);bool ok=valid&(1u<<i);
   if(y>=tops[r]&&y<tops[r]+29)std::fill(row+x0,row+x0+61,uint16_t(selected?0x3aab:ok?0x2945:0x1082));
   const char n[]={char('1'+i),0};label(row,y,x0+27,tops[r]+10,n,selected?0xffff:ok?0xce59:0x630c);
  }
 }
 label(row,y,14,184,"MORPH",0xce59);value(row,y,280,184,scenes.morph(),0xffff);
 if(y>=196&&y<218){const unsigned end=14+292*scenes.morph()/100u;std::fill(row+14,row+306,uint16_t(0x2945));std::fill(row+14,row+end,uint16_t(0xb61f));if(end<306)row[end]=0xffff;}
 label(row,y,14,225,"VOL",0x9cf3);value(row,y,38,225,mix.volume,0xffff);label(row,y,84,225,"WET",0x9cf3);value(row,y,108,225,mix.wet,0xffff);label(row,y,154,225,"FB",0x9cf3);value(row,y,172,225,mix.feedback,0xffff);label(row,y,218,225,"TONE",0x9cf3);value(row,y,254,225,tone,0xffff);
}
inline unsigned scene_lane(int y){return y>=58&&y<87?1u:y>=101&&y<130?2u:y>=144&&y<173?3u:y>=184&&y<218?4u:0u;}
inline unsigned scene_slot(int x){return x>=46&&x<314?std::min(3u,unsigned(x-46)/67u):4u;}
inline void xy_deck(uint16_t* row,unsigned y,const Settings& s,unsigned slot,const Gesture& gesture,unsigned bpm){
 std::fill_n(row,320,uint16_t(0x0862));
 static constexpr const char* sync_names[]={"FREE","1 BEAT","2 BEAT","4 BEAT"};
 label(row,y,10,23,"FX XY",0xffff);
 if(gesture.length()){label(row,y,110,23,"LOOP",0x9cf3);label(row,y,140,23,sync_names[gesture.recorded_sync_mode()],0xffff);label(row,y,220,23,"BPM",0x9cf3);value(row,y,244,23,gesture.recorded_bpm(),0xffff);}
 if(y>=29&&y<50){
  std::fill(row+8,row+92,uint16_t(gesture.sync_beats()?0x3186:0x18c5));
  std::fill(row+96,row+164,uint16_t(gesture.state()==Gesture::recording?0x7800:0x2945));
  std::fill(row+168,row+236,uint16_t(gesture.state()==Gesture::playing?0x3aab:0x2945));
  std::fill(row+240,row+316,uint16_t(0x2945));
  label(row,y,18,36,sync_names[gesture.sync_mode()],0xffff);
  label(row,y,116,36,gesture.state()==Gesture::recording?"STOP":"REC",0xffff);
  label(row,y,186,36,gesture.state()==Gesture::playing?"STOP":"PLAY",0xffff);
  label(row,y,260,36,"CLEAR",0xffff);
  if(gesture.length()){label(row,y,10,45,"PTS",0x9cf3);value(row,y,34,45,gesture.length(),0xffff);label(row,y,58,45,"BPM",0x9cf3);value(row,y,82,45,bpm,0xffff);}
 }
 constexpr unsigned left=14,right=306,top=52,bottom=176,xspan=right-left-1;
 if(y>=top&&y<bottom){
  std::fill(row+left,row+right,uint16_t(0x1082));
  if((y-top)%31==0)std::fill(row+left,row+right,uint16_t(0x2945));
  for(unsigned x=left;x<right;x+=73)row[x]=0x2945;
  const unsigned cx=left+s.wet*xspan/100u;
  const unsigned cy=top+(60u-s.feedback)*(bottom-top-1)/60u;
  if(y+1>=cy&&y<=cy+1)std::fill(row+left,row+right,uint16_t(0x3186));
  for(int d=-2;d<=2;++d){int xx=int(cx)+d;if(xx>=int(left)&&xx<int(right))row[unsigned(xx)]=0xffff;}
  if(gesture.recorded()){
   for(unsigned i=0;i<gesture.length();++i){const auto& a=gesture.point(i);const auto& b=gesture.point((i+1)%gesture.length());
    const int x1=int(left+a.wet*xspan/100u),x2=int(left+b.wet*xspan/100u);
    const int y1=int(top+(60u-a.feedback)*(bottom-top-1)/60u),y2=int(top+(60u-b.feedback)*(bottom-top-1)/60u);
    if(y1==y2){if(int(y)==y1){const int lo=std::max(int(left),std::min(x1,x2)),hi=std::min(int(right)-1,std::max(x1,x2));for(int xx=lo;xx<=hi;++xx)row[unsigned(xx)]=0x7bef;}}
    else if(int(y)>=std::min(y1,y2)&&int(y)<=std::max(y1,y2)){const int xx=x1+(x2-x1)*(int(y)-y1)/(y2-y1);if(xx>=int(left)&&xx<int(right))row[unsigned(xx)]=0x7bef;}
   }
  }
  if(gesture.length()){
   const unsigned pi=gesture.state()==Gesture::recording?gesture.length()-1:gesture.position();const auto& p=gesture.point(pi);
   const int px=int(left+p.wet*xspan/100u),py=int(top+(60u-p.feedback)*(bottom-top-1)/60u);
   if(std::abs(int(y)-py)<=2&&px>=int(left)&&px<int(right)){const int span=int(y)==py?4:1;for(int d=-span;d<=span;++d)if(px+d>=int(left)&&px+d<int(right))row[unsigned(px+d)]=0xffe0;}
  }
  label(row,y,20,58,"WET",0xce59);value(row,y,50,58,s.wet,0xffff);
  label(row,y,220,58,"FEEDBACK",0xce59);value(row,y,286,58,s.feedback,0xffff);
 }
 static constexpr const char* names[]={"DRY","WIDE","ECHO","SPACE"};
 if(y>=184&&y<214)for(unsigned i=0;i<4;++i){unsigned x0=12+i*75;std::fill(row+x0,row+x0+71,uint16_t(i==s.mode?0x3aab:0x18c5));label(row,y,x0+8,193,names[i],i==s.mode?0xffff:0xce59);}
 if(y>=218){
  std::fill_n(row,320,uint16_t(0x1082));
  for(unsigned i=0;i<4;++i){unsigned a=i*40;std::fill(row+a+1,row+a+39,uint16_t(i==slot?0x3aab:0x18c5));const char n[]={char('1'+i),0};label(row,y,a+17,225,n,i==slot?0xffff:0xce59);}
  std::fill(row+161,row+239,uint16_t(0x2945));std::fill(row+241,row+319,uint16_t(0x2945));label(row,y,183,225,"SAVE",0xffff);label(row,y,263,225,"LOAD",0xffff);
 }
}
inline unsigned xy_lane(int y){return y>=29&&y<50?3u:y>=52&&y<178?1u:y>=184&&y<214?2u:0u;}
inline void xy_touch(Settings& s,unsigned control,int x,int y,bool first){
 if(control==1){
  const unsigned px=unsigned(std::clamp(x,14,306)),py=unsigned(std::clamp(y,52,176));
  s.wet=(px-14u)*100u/292u;s.feedback=(176u-py)*60u/124u;
 }
 if(control==2&&first&&x>=12&&x<308&&unsigned(x-12)%75u<71u)s.mode=std::min(3u,unsigned(x-12)/75u);
}
inline unsigned lane(int y){return y>=55&&y<83?1u:y>=94&&y<128?2u:y>=139&&y<173?3u:y>=184&&y<218?4u:0u;}
inline void touch(Settings& s,unsigned control,int x,bool first){
 if(control==1&&first&&x>=12&&x<308&&unsigned(x-12)%75u<71u)s.mode=std::min(3u,unsigned(x-12)/75u);
 const unsigned v=unsigned(std::clamp(x-14,0,292));
 if(control==2)s.volume=v*100/292;
 if(control==3)s.wet=v*100/292;
 if(control==4)s.feedback=v*60/292;
}
}
