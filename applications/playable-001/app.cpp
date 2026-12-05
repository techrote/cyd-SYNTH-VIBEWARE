// Isolated desktop application; no target activation or shared-runtime edits.
#include "instruments/phasespace/core.hpp"
#include "instruments/chronogrid/core.hpp"
#include "membrane_compat.hpp" // exact donor with one authenticated explicit conversion
#include "instruments/xenobio/core.hpp"
#include <array>
#include <atomic>
#include <cstdint>
#include <new>
#include <algorithm>
#include <cstring>
#include <cstdlib>
#ifdef _WIN32
#define API extern "C" __declspec(dllexport)
#else
#define API extern "C" __attribute__((visibility("default")))
#endif
extern "C" void* app_new();
extern "C" void app_delete(void*);
extern "C" void app_mode(void*,unsigned);
extern "C" void app_contact(void*,unsigned,unsigned,unsigned);
extern "C" void app_cancel(void*);
extern "C" void app_block(void*,int16_t*);
extern "C" void app_frame(void*,uint16_t*);
extern "C" void app_stats(void*,uint32_t*);
namespace {
constexpr unsigned header=26, width=320, height=240, block=128;
constexpr unsigned names=5, words=32;
constexpr uint16_t colors[]={0x67df,0xf986,0x07df,0x8de0,0xb61f};
// Five-column glyphs, bit 0 at top. Only the common navigation labels use these.
const uint8_t* glyph(char c){
 static constexpr uint8_t blank[5]={};
 static constexpr uint8_t map[][5]={{0x7e,9,9,9,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},{0x3e,0x41,0x49,0x49,0x7a},{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},{0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},{0x7f,2,0x0c,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},{0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7f,1,1}};
 return c>='A'&&c<='T'?map[unsigned(c-'A')]:blank;
}
void text(uint16_t* row,unsigned y,unsigned x,const char* s,uint16_t ink){
 if(y<6||y>=20)return;
 for(;*s&&x+5<=width;++s,x+=6){const auto* g=glyph(*s);for(unsigned k=0;k<5;++k)if(g[k]&(1u<<((y-6)/2)))row[x+k]=ink;}
}
struct Event{unsigned kind,x,y;}; // 0=release, 1=press, 2=move
struct App {
 phase::Surface ps;phase::Engine pe;phase::Points pp;phase::Trace pt;
 gridseq::Surface gs;gridseq::Engine ge;std::atomic<uint32_t> gt{0};
 membrane::Engine me;membrane::Panel mp;xenobio::Engine bio;
 void* spectral=app_new();
 std::array<uint16_t,width*height> scratch{};
 std::array<Event,32> events{};unsigned count=0,id=0,mode=0,overflows=0;
 uint64_t samples=0;bool physical=false,blocked=false,body=false;
 unsigned x=160,y=100;unsigned peak=0;unsigned generation=0;
 App(){me.touch(true,false,0,0);bio.reset(0);bio.stop();}
 ~App(){if(spectral)app_delete(spectral);}
 void silence(){
  ps.cancel();int16_t zero=0;pe.render(ps.c.pack(),&zero,1);
  gs.cancel();ge.render(gs.c,&zero,1,&gt);me.panic();bio.stop();app_cancel(spectral);
  count=0;body=false;blocked=physical;++generation;peak=0;
 }
 void select(unsigned n){if(n>=names)return;silence();id=n;mode=0;app_mode(spectral,0);if(id==3)bio.reset(bio.scene);if(!physical)dispatch(0,x,y);}
 void panic(){silence();blocked=true;}
 bool enqueue(unsigned kind,unsigned px,unsigned py){
  if(kind==2&&count&&events[count-1].kind==2){events[count-1]={kind,px,py};return true;}
  if(count==events.size()){++overflows;panic();return false;}
  events[count++]={kind,px,py};return true;
 }
 void contact(bool down,int px,int py){
  if(!down){if(physical||blocked){physical=false;blocked=false;body=false;if(!enqueue(0,x,y)){blocked=false;dispatch(0,x,y);}}return;}
  const bool first=!physical;physical=true;
  if(px<0||px>=int(width)||py<0||py>=int(height)){panic();return;}
  if(blocked)return;
  if(first&&py<int(header)){const unsigned n=unsigned(px)/56;if(n>=names)panic();else select(n);blocked=true;return;}
  if(py<int(header)){panic();return;}
  if(first)body=true;
  if(!body)return;
  x=unsigned(px);y=unsigned(py-int(header))*height/(height-header);
  const bool emergency=(id==0&&y>=208&&x>=288)||(id==1&&y>=200&&x>=256)||(id==2&&y>=220)||(id==3&&y>=220&&x>=280)||(id==4&&y>=208);
  if(emergency){panic();return;}
  enqueue(first?1u:2u,x,y);
 }
 void dispatch(unsigned kind,unsigned px,unsigned py){
  const bool down=kind!=0;
  switch(id){case 0:ps.touch(down,int(px),int(py));break;case 1:gs.touch(down,int(px),int(py));break;
  case 2:me.touch(true,down,int(px),int(py));break;
  case 3:if(!down)bio.release();else bio.touch(int(px),int(py),kind==1);break;
  default:app_contact(spectral,unsigned(down),px,py);break;}
 }
 void render(int16_t* out){
  for(unsigned i=0;i<count;++i){dispatch(events[i].kind,events[i].x,events[i].y);}
  count=0;
  std::array<int16_t,block> mono{};
  switch(id){case 0:ps.tick(uint32_t(samples*1000/24000));ps.heartbeat();pe.render(ps.c.pack(),mono.data(),block,&pp);pt.drain(pp);break;
  case 1:++gs.c.seq;ge.render(gs.c,mono.data(),block,&gt);break;
  case 2:me.render(mono.data(),block);break;
  case 3:for(auto& v:mono)v=bio.sample();break;
  default:app_block(spectral,mono.data());break;}
  peak=0;for(unsigned i=0;i<block;++i){out[2*i]=out[2*i+1]=mono[i];peak=std::max(peak,unsigned(std::abs(int(mono[i]))));}samples+=block;
 }
 void frame(uint16_t* out){
  if(id==2)mp.capture(me.snapshot());
  if(id==4)app_frame(spectral,scratch.data());
  static constexpr const char* labels[]={"PHASE","GRID","MEMB","BIO","SPEC","STOP"};
  for(unsigned sy=0;sy<header;++sy){auto* row=out+sy*width;for(unsigned x0=0;x0<width;++x0){unsigned n=x0/56;row[x0]=n==5?0x7800:(n==id?(sy>=23?colors[n]:0x3186):0x1082);if(x0%56==0)row[x0]=0x0841;}
   for(unsigned n=0;n<6;++n){const unsigned tile=n==5?40u:56u;const unsigned start=n*56+(tile-6u*unsigned(std::strlen(labels[n])))/2;text(row,sy,start,labels[n],n==id?0xffff:0xc618);}}
  for(unsigned sy=header;sy<height;++sy){unsigned yy=(sy-header)*height/(height-header);auto* row=out+sy*width;
   switch(id){case 0:pt.row(ps.c,yy,row);break;case 1:gridseq::row(gs.c,gt.load(),yy,row);break;case 2:mp.row(int(yy),row);break;case 3:bio.render(int(yy),row);break;default:std::copy_n(scratch.data()+yy*width,width,row);break;}}
 }
 void set_mode(unsigned m){if(id==4&&m<=2){mode=m;app_mode(spectral,m);}}
 unsigned preset()const{switch(id){case 0:return ps.c.preset;case 1:return gs.c.scene;case 2:return unsigned(me.snapshot().scene);case 3:return unsigned(bio.scene);default:return 0;}}
 bool set_preset(unsigned p){if(p>=6||id==4)return false;silence();switch(id){case 0:ps.c.preset=p;break;case 1:gs.c=gridseq::Control{};gs.c.scene=p;gs.c.bpm=gridseq::scenes[p].bpm;gs.c.masks=gridseq::scenes[p].masks;break;case 2:me.select(p);break;case 3:bio.reset(int(p));break;default:break;}if(!physical)dispatch(0,x,y);return true;}
 void save(uint32_t* a)const{
  std::fill_n(a,words,0u);a[0]=1;a[1]=id;a[2]=ps.c.preset;a[3]=ps.c.x;a[4]=ps.c.y;a[5]=ps.c.topology;a[6]=unsigned(ps.c.alt)|(unsigned(ps.c.quant)<<1);a[7]=gs.c.scene;a[8]=gs.c.bpm;a[9]=gs.c.mute;
  for(unsigned i=0;i<4;++i){a[10+i]=gs.c.masks[i];a[14+i]=gs.c.accents[i];a[18+i]=gs.c.divs[i];a[22+i]=gs.c.rules[i];a[26+i]=gs.c.timeField[i];}a[30]=unsigned(me.snapshot().scene);a[31]=unsigned(bio.scene);
 }
 bool load(const uint32_t* a){
  if(a[0]!=1||a[1]>=names||a[2]>=6||a[3]>319||a[4]>207||a[5]>3||a[6]>3||a[7]>=6||a[8]<50||a[8]>180||a[9]>15||a[30]>=6||a[31]>=6)return false;
  for(unsigned i=0;i<4;++i){const unsigned mask=(1u<<gridseq::lengths[i])-1;if((a[10+i]&~mask)||(a[14+i]&~mask)||gridseq::safeRatio(a[18+i])!=a[18+i]||a[22+i]>2||gridseq::safeTimeField(a[26+i])!=a[26+i])return false;}
  silence();ps.c.preset=a[2];ps.c.x=a[3];ps.c.y=a[4];ps.c.topology=a[5];ps.c.alt=bool(a[6]&1);ps.c.quant=bool(a[6]&2);gs.c=gridseq::Control{};gs.c.scene=a[7];gs.c.bpm=a[8];gs.c.mute=a[9];for(unsigned i=0;i<4;++i){gs.c.masks[i]=uint16_t(a[10+i]);gs.c.accents[i]=uint16_t(a[14+i]);gs.c.divs[i]=a[18+i];gs.c.rules[i]=a[22+i];gs.c.timeField[i]=a[26+i];}me.select(a[30]);bio.reset(int(a[31]));bio.stop();id=a[1];mode=0;app_mode(spectral,0);if(!physical)dispatch(0,x,y);return true;
 }
};
}
API void* vi_new(){auto* a=new(std::nothrow) App;if(a&&!a->spectral){delete a;return nullptr;}return a;}
API void vi_delete(void* p){delete static_cast<App*>(p);}
API void vi_contact(void* p,unsigned down,int x,int y){static_cast<App*>(p)->contact(down!=0,x,y);}
API void vi_cancel(void* p){static_cast<App*>(p)->panic();}
API void vi_select(void* p,unsigned n){static_cast<App*>(p)->select(n);}
API void vi_mode(void* p,unsigned m){static_cast<App*>(p)->set_mode(m);}
API unsigned vi_preset(void* p,unsigned n){return unsigned(static_cast<App*>(p)->set_preset(n));}
API void vi_block(void* p,int16_t* pcm){static_cast<App*>(p)->render(pcm);}
API void vi_frame(void* p,uint16_t* rgb){static_cast<App*>(p)->frame(rgb);}
API void vi_save(void* p,uint32_t* a){static_cast<App*>(p)->save(a);}
API unsigned vi_load(void* p,const uint32_t* a){return unsigned(static_cast<App*>(p)->load(a));}
API void vi_stats(void* p,uint32_t* a){auto& v=*static_cast<App*>(p);a[0]=v.id;a[1]=v.preset();a[2]=v.peak;a[3]=v.generation;a[4]=v.mode;a[5]=v.overflows;a[6]=uint32_t(v.samples);app_stats(v.spectral,a+7);}
