#ifdef NDEBUG
#undef NDEBUG
#endif
#include "polyphase.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
extern "C" void* vi_new();
extern "C" void vi_delete(void*);
extern "C" void vi_select(void*,unsigned);
extern "C" void vi_contact(void*,unsigned,int,int);
extern "C" void vi_cancel(void*);
extern "C" void vi_block(void*,int16_t*);
extern "C" void vi_frame(void*,uint16_t*);
extern "C" void vi_poly_key(void*,unsigned,unsigned);
extern "C" void vi_poly_get(void*,uint32_t*);
extern "C" unsigned vi_poly_set(void*,const uint32_t*);
int main(){
 using polyphase::Instrument;
 Instrument p;std::array<int16_t,128> mono{};
 assert(!p.set({6,0,0})&&!p.set({0,4,0})&&!p.set({0,0,101}));
 for(unsigned i=0;i<8;++i)assert(p.key(i,true,true));
 p.render(mono.data());assert(p.active_count()==8&&p.gates()==255);
 for(unsigned i=8;i<18;++i)p.key(i,true,true);
 for(unsigned k=0;k<4;++k)p.render(mono.data());
 assert(p.active_count()==8&&p.gates()==(255u<<10));
 for(unsigned i=10;i<18;++i)p.key(i,false,true);
 for(unsigned k=0;k<4;++k)p.render(mono.data());
 assert(p.gates()==(255u<<2));
 for(unsigned i=0;i<18;++i)p.key(i,false,true);
 for(unsigned k=0;k<4;++k)p.render(mono.data());
 assert(!p.active_count());for(auto v:mono)assert(!v);
 p.settings.chord=2;p.play(0);p.render(mono.data());assert(p.gates()==0x55);
 p.sustain_toggle();p.release_touch();p.render(mono.data());assert(p.gates()==0x55);
 p.sustain_toggle();for(unsigned k=0;k<4;++k)p.render(mono.data());assert(!p.gates());
 p.settings.chord=3;p.play(16);p.render(mono.data());assert(p.gates()==(1u<<16)); // no wrap/duplicate above donor range
 p.panic();p.key(0,true,true);p.render(mono.data());p.panic();assert(!p.key(0,true,true));p.render(mono.data());for(auto v:mono)assert(!v);
 p.key(0,false,true);assert(p.key(0,true,true));p.render(mono.data());assert(p.gates()==1);
 // Actual app ABI, keyboard state tracked across instrument changes.
 auto* a=vi_new();assert(a);std::array<int16_t,256> pcm{};std::array<uint16_t,76800> rgb{};uint32_t info[7]{};
 vi_poly_key(a,2,1);vi_select(a,5);vi_poly_key(a,2,1);vi_block(a,pcm.data());vi_poly_get(a,info);assert(!info[3]);
 vi_poly_key(a,2,0);vi_poly_key(a,2,1);vi_poly_key(a,4,1);vi_block(a,pcm.data());vi_poly_get(a,info);assert(info[3]==20);
 vi_cancel(a);vi_poly_key(a,2,1);vi_poly_key(a,4,1);for(unsigned k=0;k<20;++k){vi_block(a,pcm.data());for(auto v:pcm)assert(!v);}
 vi_poly_key(a,2,0);vi_poly_key(a,4,0);vi_poly_key(a,0,1);vi_block(a,pcm.data());vi_poly_get(a,info);assert(info[3]==1);
 vi_select(a,0);vi_select(a,5);vi_poly_key(a,0,1);vi_block(a,pcm.data());vi_poly_get(a,info);assert(!info[3]);vi_poly_key(a,0,0);
 const uint32_t s[]={2,1,75};assert(vi_poly_set(a,s));
 // touchscreen bottom-left pad, then slide to next note.
 vi_contact(a,1,10,180);vi_block(a,pcm.data());vi_poly_get(a,info);assert(info[3]==0x15);vi_frame(a,rgb.data());
 vi_contact(a,1,45,180);for(unsigned k=0;k<4;++k)vi_block(a,pcm.data());vi_poly_get(a,info);assert(info[3]==0x2a);
 vi_contact(a,0,0,0);for(unsigned k=0;k<4;++k)vi_block(a,pcm.data());vi_poly_get(a,info);assert(!info[3]&&!info[5]);for(auto v:pcm)assert(!v);
 // 30 seconds of actual polyphonic rendering with deterministic changing chords.
 unsigned peak=0,nonzero=0;
 for(unsigned k=0;k<5625;++k){if(k%75==0){for(unsigned n=0;n<18;++n)vi_poly_key(a,n,0);for(unsigned n=0;n<8;++n)vi_poly_key(a,(k/75+n)%18,1);}vi_block(a,pcm.data());for(unsigned j=0;j<256;j+=2){assert(pcm[j]==pcm[j+1]);peak=std::max(peak,unsigned(std::abs(int(pcm[j]))));nonzero+=unsigned(pcm[j]!=0);}if(k%6==0)vi_frame(a,rgb.data());vi_poly_get(a,info);assert(info[5]<=8);}
 assert(peak<=20800&&nonzero>1000);vi_cancel(a);vi_block(a,pcm.data());for(auto v:pcm)assert(!v);vi_delete(a);
 std::printf("Eight-voice newest-note allocation, release, chord, sustain, held-key fencing, touchscreen slide and 30s polyphonic stress PASS; peak=%u nonzero=%u; instrument storage=%zu B\n",peak,nonzero,sizeof(Instrument));
}
