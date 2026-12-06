#ifdef NDEBUG
#undef NDEBUG
#endif
#include "performance.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
extern "C" void* vi_new();
extern "C" void vi_delete(void*);
extern "C" void vi_select(void*,unsigned);
extern "C" void vi_contact(void*,unsigned,int,int);
extern "C" void vi_cancel(void*);
extern "C" void vi_block(void*,int16_t*);
extern "C" void vi_frame(void*,uint16_t*);
extern "C" void vi_mix_toggle(void*);
extern "C" unsigned vi_ui_poll(void*);
extern "C" unsigned vi_ui_slot(void*,unsigned);
extern "C" unsigned vi_ui_page(void*);
extern "C" unsigned vi_runtime_set(void*,const uint32_t*);
extern "C" void vi_runtime_get(void*,uint32_t*);
extern "C" void vi_gesture_get(void*,uint32_t*);
extern "C" void vi_scene_get(void*,uint32_t*);
extern "C" void vi_mix_get(void*,uint32_t*);
extern "C" unsigned vi_mix_set(void*,const uint32_t*);
extern "C" void vi_poly_get(void*,uint32_t*);
extern "C" unsigned vi_poly_set(void*,const uint32_t*);
extern "C" void vi_stats(void*,uint32_t*);
int main(){
 performance::Mix m;int16_t out[2]{};
 for(int x=-32768;x<=32767;++x){m.process(int16_t(x),out);assert(out[0]==x&&out[1]==x);}
 assert(!m.set({101,0,0,0})&&!m.set({100,4,0,0})&&!m.set({100,0,101,0})&&!m.set({100,0,0,61}));
 assert(sizeof(performance::Scenes)<=64);performance::Scenes sb;performance::Settings ss{};unsigned tone=55;
 assert(!sb.select_a(0)&&!sb.select_b(1)&&!sb.apply(ss,tone,50));
 sb.capture(0,{90,2,20,10},30);sb.capture(1,{70,3,80,50},90);assert(sb.select_a(0)&&sb.select_b(1));
 assert(sb.apply(ss,tone,50)&&ss.volume==80&&ss.mode==3&&ss.wet==50&&ss.feedback==30&&tone==60);
 assert(m.set({0,0,35,35}));int prior=12000;
 for(unsigned i=0;i<260;++i){m.process(12000,out);assert(out[0]<=prior&&prior-out[0]<=48&&out[0]==out[1]);prior=out[0];}assert(!prior);
 for(unsigned mode=1;mode<=3;++mode){
  assert(m.set({100,mode,80,60}));m.reset();
  for(unsigned i=0;i<8192;++i)m.process(0,out);
  unsigned differences=0;bool delayed=false;
  for(unsigned i=0;i<30000;++i){m.process(i==0?12000:0,out);differences+=unsigned(out[0]!=out[1]);if(i>0&&(out[0]||out[1]))delayed=true;}
  assert(differences&&delayed);m.reset();for(unsigned i=0;i<8192;++i){m.process(0,out);assert(!out[0]&&!out[1]);}
 }
 // Tempo-relative gesture targets remain inside the fixed buffer at all BPM bounds.
 performance::Gesture sync;performance::Settings psync{};
 sync.cycle_sync();sync.record(psync,60);for(unsigned k=0;k<300&&sync.state()==performance::Gesture::recording;++k)for(unsigned j=0;j<performance::Gesture::stride;++j)sync.tick(psync);assert(sync.length()==47&&sync.state()==performance::Gesture::playing&&sync.sync_beats()==1);
 sync.clear();sync.cycle_sync();sync.record(psync,137);for(unsigned k=0;k<300&&sync.state()==performance::Gesture::recording;++k)for(unsigned j=0;j<performance::Gesture::stride;++j)sync.tick(psync);assert(sync.length()==42&&sync.state()==performance::Gesture::playing&&sync.sync_beats()==2);
 sync.clear();sync.cycle_sync();sync.record(psync,60);for(unsigned k=0;k<300&&sync.state()==performance::Gesture::recording;++k)for(unsigned j=0;j<performance::Gesture::stride;++j)sync.tick(psync);assert(sync.length()==188&&sync.state()==performance::Gesture::playing&&sync.sync_beats()==4&&sync.length()<=performance::Gesture::capacity);
 auto* a=vi_new();assert(a);std::array<int16_t,256> pcm{};std::array<uint16_t,76800> rgb{};
 uint32_t settings[5]{};vi_mix_get(a,settings);assert(settings[0]==100&&settings[1]==0&&!settings[4]);
 vi_contact(a,1,260,10);vi_contact(a,0,0,0);vi_mix_get(a,settings);assert(settings[4]);
 vi_contact(a,1,176,68);vi_contact(a,0,0,0);vi_mix_get(a,settings);assert(settings[1]==2);
 vi_contact(a,1,14,110);vi_contact(a,1,306,165);vi_contact(a,0,0,0);vi_mix_get(a,settings);assert(settings[0]==100&&settings[2]==35);
 vi_contact(a,1,160,155);vi_contact(a,0,0,0);vi_mix_get(a,settings);assert(settings[2]==50);
 vi_frame(a,rgb.data());assert(rgb[100*320+10]!=rgb[65*320+170]);
 // Native touchscreen preset strip: slots are stateful, save/load are one-shot commands.
 assert(vi_ui_slot(a,3)&&!vi_ui_slot(a,4)&&(vi_ui_poll(a)&3u)==3u);
 vi_contact(a,1,95,230);assert((vi_ui_poll(a)&3u)==2u);vi_contact(a,0,0,0);
 vi_contact(a,1,190,230);assert((vi_ui_poll(a)>>8)==1u);vi_contact(a,0,0,0);assert((vi_ui_poll(a)>>8)==0u);
 vi_contact(a,1,280,230);assert((vi_ui_poll(a)>>8)==2u);vi_contact(a,0,0,0);
 vi_mix_toggle(a);vi_mix_get(a,settings);assert(!settings[4]&&vi_ui_page(a)==2);vi_mix_toggle(a);assert(vi_ui_page(a)==3);vi_mix_toggle(a);assert(vi_ui_page(a)==4);vi_mix_toggle(a);assert(vi_ui_page(a)==0);
 // MIX tab cycles instrument -> MIX -> SYSTEM -> XY -> SCENE -> instrument. Runtime/status input is validated.
 assert(vi_ui_page(a)==0);vi_mix_toggle(a);assert(vi_ui_page(a)==1);vi_mix_toggle(a);assert(vi_ui_page(a)==2);
 const uint32_t runtime[]={4,6,3,7,1,1,0,99};assert(vi_runtime_set(a,runtime));uint32_t got[8]{};vi_runtime_get(a,got);for(unsigned i=0;i<8;++i)assert(got[i]==runtime[i]);
 const uint32_t bad_runtime[]={4,33,3,7,1,1,0,99};assert(!vi_runtime_set(a,bad_runtime));
 vi_contact(a,1,70,230);assert((vi_ui_poll(a)>>8)==3u);vi_contact(a,0,0,0);
 vi_contact(a,1,240,230);assert((vi_ui_poll(a)>>8)==4u);vi_contact(a,0,0,0);
 vi_mix_toggle(a);assert(vi_ui_page(a)==3);
 // XY page: pad owns wet/feedback across drags; effect tap owns mode.
 vi_contact(a,1,100,100);vi_mix_get(a,settings);const auto wet0=settings[2],fb0=settings[3],mode0=settings[1];
 vi_contact(a,1,280,198);vi_mix_get(a,settings);assert(settings[1]==mode0&&settings[2]!=wet0&&settings[3]!=fb0);vi_contact(a,0,0,0);
 const auto wet1=settings[2],fb1=settings[3];vi_contact(a,1,190,198);vi_mix_get(a,settings);assert(settings[1]==2);vi_contact(a,1,20,60);vi_mix_get(a,settings);assert(settings[1]==2&&settings[2]==wet1&&settings[3]==fb1);vi_contact(a,0,0,0);
 vi_contact(a,1,95,230);assert((vi_ui_poll(a)&3u)==2u);vi_contact(a,0,0,0);
 // Fixed-memory XY gesture record/play/clear.
 uint32_t gesture[9]{};
 vi_contact(a,1,110,38);vi_contact(a,0,0,0);vi_gesture_get(a,gesture);assert(gesture[0]==1&&gesture[1]>=1&&gesture[3]==256&&gesture[4]==4);
 for(unsigned k=0;k<80;++k){if(k%8==0){vi_contact(a,1,30+int(k*3),60+int(k%50));vi_contact(a,0,0,0);}vi_block(a,pcm.data());}
 vi_contact(a,1,110,38);vi_contact(a,0,0,0);vi_gesture_get(a,gesture);assert(gesture[0]==2&&gesture[1]>10);
 auto loop_len=gesture[1];uint32_t last_wet=0;unsigned changes=0;for(unsigned k=0;k<loop_len*4+8;++k){vi_block(a,pcm.data());vi_mix_get(a,settings);changes+=unsigned(k&&settings[2]!=last_wet);last_wet=settings[2];}assert(changes>4);
 vi_contact(a,1,100,100);vi_contact(a,0,0,0);vi_gesture_get(a,gesture);assert(gesture[0]==0&&gesture[1]==loop_len);
 vi_contact(a,1,190,38);vi_contact(a,0,0,0);vi_gesture_get(a,gesture);assert(gesture[0]==2);vi_cancel(a);vi_gesture_get(a,gesture);assert(gesture[0]==0&&gesture[1]==loop_len);
 vi_contact(a,0,0,0); // release panic lock; XY page remains active
 vi_contact(a,1,270,38);vi_contact(a,0,0,0);vi_gesture_get(a,gesture);assert(gesture[0]==0&&gesture[1]==0);
 vi_mix_toggle(a);assert(vi_ui_page(a)==4);
 // Live scene snapshots capture mixer + POLYPHASE tone and morph without DSP advance.
 uint32_t scene[8]{},info[9]{},scene_stats0[15]{},scene_stats1[15]{};vi_stats(a,scene_stats0);const auto scene_samples0=scene_stats0[6];
 const uint32_t ma[]={90,2,20,10};assert(vi_mix_set(a,ma));const uint32_t pa[]={2,1,30,0,120};assert(vi_poly_set(a,pa));
 vi_contact(a,1,65,65);vi_contact(a,0,0,0); // CAP 1
 const uint32_t mb[]={70,3,80,50};assert(vi_mix_set(a,mb));const uint32_t pb[]={2,1,90,0,120};assert(vi_poly_set(a,pb));
 vi_contact(a,1,132,65);vi_contact(a,0,0,0); // CAP 2
 vi_contact(a,1,65,108);vi_contact(a,0,0,0); // A1
 vi_contact(a,1,132,151);vi_contact(a,0,0,0); // B2
 vi_contact(a,1,160,200);vi_contact(a,0,0,0);vi_mix_get(a,settings);vi_poly_get(a,info);vi_scene_get(a,scene);
 assert(scene[0]==3&&scene[1]==0&&scene[2]==1&&scene[3]>=49&&scene[3]<=50);assert(settings[0]==80&&settings[1]==3&&settings[2]==50&&settings[3]==30&&info[2]==60);
 vi_stats(a,scene_stats1);assert(scene_stats1[6]==scene_samples0);
 vi_mix_toggle(a);assert(vi_ui_page(a)==0);
 for(unsigned id=0;id<5;++id)for(unsigned mode=1;mode<=3;++mode){
  vi_select(a,id);vi_contact(a,0,0,0);uint32_t s[]={100,mode,60,45};assert(vi_mix_set(a,s));
  if(id==1)vi_contact(a,1,20,225);else vi_contact(a,1,110,100);
  vi_block(a,pcm.data());if(id==1)vi_contact(a,0,0,0);
  unsigned nonzero=0,different=0;for(unsigned k=0;k<375;++k){if(id!=1&&k%8==0)vi_contact(a,1,110+int(k%40),100);vi_block(a,pcm.data());for(unsigned i=0;i<256;i+=2){nonzero+=unsigned(pcm[i]||pcm[i+1]);different+=unsigned(pcm[i]!=pcm[i+1]);}}
  assert(nonzero>100&&different>100);
  vi_cancel(a);vi_contact(a,1,130,100);for(unsigned k=0;k<80;++k){vi_block(a,pcm.data());for(auto v:pcm)assert(!v);}
  vi_contact(a,0,0,0);vi_block(a,pcm.data());for(auto v:pcm)assert(!v);
 }
 vi_delete(a);std::puts("65536 dry PCM values exact; gain slew, invalid settings, stereo impulse tails/reset; 15 actual engine/effect pairs, touchscreen drag lane and stale-contact panic PASS");
}
