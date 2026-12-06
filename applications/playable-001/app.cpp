// Isolated desktop application; no target activation or shared-runtime edits.
#include "instruments/phasespace/core.hpp"
#include "instruments/chronogrid/core.hpp"
#include "membrane_compat.hpp" // exact donor with one authenticated explicit conversion
#include "instruments/xenobio/core.hpp"
#include "performance.hpp"
#include "polyphase.hpp"
#include "system_view.hpp"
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
constexpr unsigned names=6, words=32;
constexpr uint16_t colors[]={0x67df,0xf986,0x07df,0x8de0,0xb61f,0xff26};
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
 polyphase::Instrument poly;performance::Mix mix;performance::Gesture gesture;performance::Scenes scenes;systemview::Runtime runtime;
 bool mix_page=false,system_page=false,performance_page=false,scene_page=false,muted=false;unsigned mix_lane=0,preset_slot=0,ui_command=0;
 App(){me.touch(true,false,0,0);bio.reset(0);bio.stop();}
 ~App(){if(spectral)app_delete(spectral);}
 void silence(){
  ps.cancel();int16_t zero=0;pe.render(ps.c.pack(),&zero,1);
  gs.cancel();ge.render(gs.c,&zero,1,&gt);me.panic();bio.stop();app_cancel(spectral);poly.panic();
  count=0;body=false;blocked=physical;++generation;peak=0;mix.reset();gesture.stop();
 }
 void select(unsigned n){if(n>=names)return;silence();id=n;mode=0;mix_page=system_page=performance_page=scene_page=false;muted=false;app_mode(spectral,0);if(id==3)bio.reset(bio.scene);if(!physical)dispatch(0,x,y);}
 void panic(){silence();blocked=true;muted=true;}
 void toggle_mix(){enqueue(0,x,y);body=false;blocked=physical;mix_lane=0;
  if(!mix_page&&!system_page&&!performance_page&&!scene_page)mix_page=true;
  else if(mix_page){mix_page=false;system_page=true;}
  else if(system_page){system_page=false;performance_page=true;}
  else if(performance_page){performance_page=false;scene_page=true;}
  else scene_page=false;}
 bool enqueue(unsigned kind,unsigned px,unsigned py){
  if(kind==2&&count&&events[count-1].kind==2){events[count-1]={kind,px,py};return true;}
  if(count==events.size()){++overflows;panic();return false;}
  events[count++]={kind,px,py};return true;
 }
 void contact(bool down,int px,int py){
  if(!down){if(physical||blocked){physical=false;blocked=false;body=false;mix_lane=0;if(!enqueue(0,x,y)){blocked=false;dispatch(0,x,y);}}return;}
  const bool first=!physical;physical=true;
  if(px<0||px>=int(width)||py<0||py>=int(height)){panic();return;}
  if(blocked)return;
  if(first&&py<int(header)){if(px>=280)panic();else if(px>=240)toggle_mix();else select(unsigned(px)/40);blocked=true;return;}
  if(py<int(header)){panic();return;}
  if(system_page){
   if(first&&py>=218)ui_command=px<160?3u:4u;
   return;
  }
  if(performance_page){
   if(first&&py>=218){mix_lane=0;if(px<160)preset_slot=std::min(3u,unsigned(px)/40u);else ui_command=px<240?1u:2u;return;}
   if(first)mix_lane=performance::xy_lane(py);
   if(mix_lane==3&&first){
    if(px<92)gesture.cycle_sync();
    else if(px>=96&&px<164){if(gesture.state()==performance::Gesture::recording)gesture.finish();else {commit_controls();gesture.record(mix.settings,poly.settings.bpm);}}
    else if(px>=168&&px<236)gesture.toggle_play();
    else if(px>=240){gesture.clear();}
    return;
   }
   if(mix_lane==1&&first)gesture.manual();
   performance::xy_touch(mix.settings,mix_lane,px,py,first);return;
  }
  if(scene_page){
   if(first)mix_lane=performance::scene_lane(py);
   const unsigned slot=performance::scene_slot(px);
   if(mix_lane==1&&first&&slot<4){commit_controls();scenes.capture(slot,mix.settings,poly.settings.tone);}
   else if(mix_lane==2&&first&&slot<4){commit_controls();if(scenes.select_a(slot)){auto next=mix.settings;unsigned tone=poly.settings.tone;if(scenes.apply(next,tone,scenes.morph())){gesture.manual();mix.settings=next;poly.settings.tone=tone;}}}
   else if(mix_lane==3&&first&&slot<4){commit_controls();if(scenes.select_b(slot)){auto next=mix.settings;unsigned tone=poly.settings.tone;if(scenes.apply(next,tone,scenes.morph())){gesture.manual();mix.settings=next;poly.settings.tone=tone;}}}
   else if(mix_lane==4){commit_controls();const unsigned v=unsigned(std::clamp(px-14,0,292))*100u/292u;auto next=mix.settings;unsigned tone=poly.settings.tone;if(scenes.apply(next,tone,v)){if(first)gesture.manual();mix.settings=next;poly.settings.tone=tone;}}
   return;
  }
  if(mix_page){
   if(first&&py>=218){mix_lane=0;if(px<160)preset_slot=std::min(3u,unsigned(px)/40u);else ui_command=px<240?1u:2u;return;}
   if(first)mix_lane=performance::lane(py);
   performance::touch(mix.settings,mix_lane,px,first);return;
  }
  if(first){body=true;muted=false;}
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
  case 4:app_contact(spectral,unsigned(down),px,py);break;
  default:poly.contact(down,px,py,kind==1);break;}
 }
 void commit_controls(){
  for(unsigned i=0;i<count;++i)dispatch(events[i].kind,events[i].x,events[i].y);
  count=0;
 }
 void render(int16_t* out){
  commit_controls();
  gesture.tick(mix.settings);
  std::array<int16_t,block> mono{};
  switch(id){case 0:ps.tick(uint32_t(samples*1000/24000));ps.heartbeat();pe.render(ps.c.pack(),mono.data(),block,&pp);pt.drain(pp);break;
  case 1:++gs.c.seq;ge.render(gs.c,mono.data(),block,&gt);break;
  case 2:me.render(mono.data(),block);break;
  case 3:for(auto& v:mono)v=bio.sample();break;
  case 4:app_block(spectral,mono.data());break;
  default:poly.render(mono.data());break;}
  peak=0;for(unsigned i=0;i<block;++i){if(muted){out[2*i]=out[2*i+1]=0;}else mix.process(mono[i],out+2*i);peak=std::max(peak,std::max(unsigned(std::abs(int(out[2*i]))),unsigned(std::abs(int(out[2*i+1])))));}samples+=block;
 }
 void frame(uint16_t* out){
  if(!mix_page&&!system_page&&!performance_page&&!scene_page&&id==2)mp.capture(me.snapshot());
  if(!mix_page&&!system_page&&!performance_page&&!scene_page&&id==4)app_frame(spectral,scratch.data());
  static constexpr const char* labels[]={"PHASE","GRID","MEMB","BIO","SPEC","POLY","MIX","STOP"};
  for(unsigned sy=0;sy<header;++sy){auto* row=out+sy*width;
   for(unsigned n=0;n<8;++n){const unsigned start=n*40,tile=40;const bool selected=n==6?(mix_page||system_page||performance_page||scene_page):n==id&&!mix_page&&!system_page&&!performance_page&&!scene_page;const char* name=n==6?(system_page?"SYS":performance_page?"XY":scene_page?"SCN":labels[n]):labels[n];
    std::fill(row+start,row+start+tile,uint16_t(n==7?0x7800:selected?(sy>=23?(n<6?colors[n]:uint16_t(0x67df)):uint16_t(0x3186)):uint16_t(0x1082)));row[start]=0x0841;
    performance::label(row,sy,start+(tile-6u*unsigned(std::strlen(name)))/2,6,name,selected?0xffff:0xc618,1,2);}}
  if(mix_page){for(unsigned sy=header;sy<height;++sy)performance::deck(out+sy*width,sy,mix.settings,preset_slot);return;}
  if(system_page){uint32_t st[8]{};app_stats(spectral,st);for(unsigned sy=header;sy<height;++sy)systemview::page(out+sy*width,sy,id,peak,generation,overflows,mode,mix.settings.mode,st[0],st[1],st[3],st[4],runtime);return;}
  if(performance_page){for(unsigned sy=header;sy<height;++sy)performance::xy_deck(out+sy*width,sy,mix.settings,preset_slot,gesture,poly.settings.bpm);return;}
  if(scene_page){for(unsigned sy=header;sy<height;++sy)performance::scene_deck(out+sy*width,sy,scenes,mix.settings,poly.settings.tone);return;}
  for(unsigned sy=header;sy<height;++sy){unsigned yy=(sy-header)*height/(height-header);auto* row=out+sy*width;
   switch(id){case 0:pt.row(ps.c,yy,row);break;case 1:gridseq::row(gs.c,gt.load(),yy,row);break;case 2:mp.row(int(yy),row);break;case 3:bio.render(int(yy),row);break;case 4:std::copy_n(scratch.data()+yy*width,width,row);break;default:poly.row(yy,row);break;}}
 }
 void set_mode(unsigned m){if(id==4&&m<=2){mode=m;app_mode(spectral,m);}}
 unsigned preset()const{switch(id){case 0:return ps.c.preset;case 1:return gs.c.scene;case 2:return unsigned(me.snapshot().scene);case 3:return unsigned(bio.scene);case 5:return poly.settings.patch;default:return 0;}}
 bool set_preset(unsigned p){if(p>=6||id==4)return false;silence();muted=false;switch(id){case 0:ps.c.preset=p;break;case 1:gs.c=gridseq::Control{};gs.c.scene=p;gs.c.bpm=gridseq::scenes[p].bpm;gs.c.masks=gridseq::scenes[p].masks;break;case 2:me.select(p);break;case 3:bio.reset(int(p));break;case 5:poly.settings.patch=p;break;default:break;}if(!physical)dispatch(0,x,y);return true;}
 void save(uint32_t* a)const{
  std::fill_n(a,words,0u);a[0]=1;a[1]=id;a[2]=ps.c.preset;a[3]=ps.c.x;a[4]=ps.c.y;a[5]=ps.c.topology;a[6]=unsigned(ps.c.alt)|(unsigned(ps.c.quant)<<1);a[7]=gs.c.scene;a[8]=gs.c.bpm;a[9]=gs.c.mute;
  for(unsigned i=0;i<4;++i){a[10+i]=gs.c.masks[i];a[14+i]=gs.c.accents[i];a[18+i]=gs.c.divs[i];a[22+i]=gs.c.rules[i];a[26+i]=gs.c.timeField[i];}a[30]=unsigned(me.snapshot().scene);a[31]=unsigned(bio.scene);
 }
 bool load(const uint32_t* a){
  if(a[0]!=1||a[1]>=names||a[2]>=6||a[3]>319||a[4]>207||a[5]>3||a[6]>3||a[7]>=6||a[8]<50||a[8]>180||a[9]>15||a[30]>=6||a[31]>=6)return false;
  for(unsigned i=0;i<4;++i){const unsigned mask=(1u<<gridseq::lengths[i])-1;if((a[10+i]&~mask)||(a[14+i]&~mask)||gridseq::safeRatio(a[18+i])!=a[18+i]||a[22+i]>2||gridseq::safeTimeField(a[26+i])!=a[26+i])return false;}
  silence();muted=false;mix_page=system_page=performance_page=scene_page=false;ps.c.preset=a[2];ps.c.x=a[3];ps.c.y=a[4];ps.c.topology=a[5];ps.c.alt=bool(a[6]&1);ps.c.quant=bool(a[6]&2);gs.c=gridseq::Control{};gs.c.scene=a[7];gs.c.bpm=a[8];gs.c.mute=a[9];for(unsigned i=0;i<4;++i){gs.c.masks[i]=uint16_t(a[10+i]);gs.c.accents[i]=uint16_t(a[14+i]);gs.c.divs[i]=a[18+i];gs.c.rules[i]=a[22+i];gs.c.timeField[i]=a[26+i];}me.select(a[30]);bio.reset(int(a[31]));bio.stop();id=a[1];mode=0;app_mode(spectral,0);if(!physical)dispatch(0,x,y);return true;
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
API void vi_commit_controls(void* p){static_cast<App*>(p)->commit_controls();}
API void vi_save(void* p,uint32_t* a){static_cast<App*>(p)->save(a);}
API unsigned vi_load(void* p,const uint32_t* a){return unsigned(static_cast<App*>(p)->load(a));}
API void vi_stats(void* p,uint32_t* a){auto& v=*static_cast<App*>(p);a[0]=v.id;a[1]=v.preset();a[2]=v.peak;a[3]=v.generation;a[4]=v.mode;a[5]=v.overflows;a[6]=uint32_t(v.samples);app_stats(v.spectral,a+7);}
API void vi_mix_toggle(void* p){static_cast<App*>(p)->toggle_mix();}
API unsigned vi_ui_poll(void* p){auto& a=*static_cast<App*>(p);const unsigned v=(a.ui_command<<8)|a.preset_slot;a.ui_command=0;return v;}
API unsigned vi_ui_slot(void* p,unsigned slot){if(slot>3)return 0;static_cast<App*>(p)->preset_slot=slot;return 1;}
API unsigned vi_ui_page(void* p){const auto& a=*static_cast<App*>(p);return a.scene_page?4u:a.performance_page?3u:a.system_page?2u:a.mix_page?1u:0u;}
API void vi_scene_get(void* p,uint32_t* a){const auto& s=static_cast<App*>(p)->scenes;a[0]=s.valid_mask();a[1]=s.a();a[2]=s.b();a[3]=s.morph();for(unsigned i=0;i<4;++i)a[4+i]=s.slot(i).tone;}
API void vi_gesture_get(void* p,uint32_t* a){const auto& g=static_cast<App*>(p)->gesture;a[0]=g.state();a[1]=g.length();a[2]=g.position();a[3]=performance::Gesture::capacity;a[4]=performance::Gesture::stride;a[5]=g.sync_beats();a[6]=g.target();a[7]=g.recorded_sync_beats();a[8]=g.recorded_bpm();}
API unsigned vi_runtime_set(void* p,const uint32_t* a){return unsigned(static_cast<App*>(p)->runtime.set(a));}
API void vi_runtime_get(void* p,uint32_t* a){const auto& r=static_cast<App*>(p)->runtime;a[0]=r.queued;a[1]=r.target;a[2]=r.empty;a[3]=r.resets;a[4]=r.profile;a[5]=r.recording;a[6]=r.writer;a[7]=r.frames;}
API void vi_mix_get(void* p,uint32_t* a){const auto& v=*static_cast<App*>(p);const auto& s=v.mix.settings;a[0]=s.volume;a[1]=s.mode;a[2]=s.wet;a[3]=s.feedback;a[4]=unsigned(v.mix_page);}
API unsigned vi_mix_set(void* p,const uint32_t* a){return unsigned(static_cast<App*>(p)->mix.set({a[0],a[1],a[2],a[3]}));}
API void vi_poly_key(void* p,unsigned note,unsigned down){auto& a=*static_cast<App*>(p);if(a.poly.key(note,down!=0,a.id==5))a.muted=false;}
API void vi_poly_get(void* p,uint32_t* a){const auto& v=static_cast<App*>(p)->poly;const auto& s=v.settings;a[0]=s.patch;a[1]=s.chord;a[2]=s.tone;a[3]=v.gates();a[4]=v.requested();a[5]=v.active_count();a[6]=unsigned(v.sustain());a[7]=s.arp;a[8]=s.bpm;}
API unsigned vi_poly_set(void* p,const uint32_t* a){return unsigned(static_cast<App*>(p)->poly.set({a[0],a[1],a[2],a[3],a[4]}));}
