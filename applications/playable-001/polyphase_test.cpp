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
extern "C" void vi_commit_controls(void*);
extern "C" void vi_stats(void*,uint32_t*);
extern "C" void vi_frame(void*,uint16_t*);
extern "C" void vi_poly_key(void*,unsigned,unsigned);
extern "C" void vi_poly_get(void*,uint32_t*);
extern "C" unsigned vi_poly_set(void*,const uint32_t*);
int main(){
 using polyphase::Instrument;
 Instrument p;std::array<int16_t,128> mono{};
 assert(!p.set({6,0,0,0,120})&&!p.set({0,4,0,0,120})&&!p.set({0,0,101,0,120})&&!p.set({0,0,55,4,120})&&!p.set({0,0,55,0,59})&&!p.set({0,0,55,0,241}));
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

 // Block-bounded arpeggiator: UP/DOWN/BOUNCE, rhythmic gate-off, 60..240 BPM.
 Instrument arp;assert(arp.set({0,0,60,1,240}));arp.key(0,true,true);arp.key(2,true,true);arp.key(4,true,true);
 std::array<uint32_t,8> seen{};unsigned seen_n=0;uint32_t prior=0;bool gap=false;
 for(unsigned k=0;k<120;++k){arp.render(mono.data());auto g=arp.gates();if(!g)gap=true;if(g&&g!=prior&&seen_n<seen.size())seen[seen_n++]=g;prior=g;}
 assert(gap&&seen_n>=4&&seen[0]==1&&seen[1]==4&&seen[2]==16&&seen[3]==1);
 // Bottom ownership persists across vertical crossings until release.
 Instrument cross;const auto tone0=cross.settings.tone;cross.contact(true,20,225,true);const auto arp0=cross.settings.arp;cross.contact(true,300,80,false);assert(cross.settings.arp==arp0&&cross.settings.tone==tone0);cross.contact(false,0,0,false);
 cross.contact(true,220,225,true);const auto bpm0=cross.settings.bpm;cross.contact(true,300,80,false);assert(cross.settings.bpm==bpm0&&cross.settings.tone==tone0);cross.contact(true,300,225,false);assert(cross.settings.bpm>bpm0&&cross.settings.tone==tone0);cross.contact(false,0,0,false);
 cross.contact(true,300,80,true);assert(cross.settings.tone>tone0);cross.contact(false,0,0,false);
 // Bottom controls latch to the initial target: mode tap cannot become a BPM drag.
 auto before_bpm=arp.settings.bpm;arp.contact(true,20,225,true);auto mode_after=arp.settings.arp;arp.contact(true,300,225,false);assert(arp.settings.arp==mode_after&&arp.settings.bpm==before_bpm);arp.contact(false,0,0,false);
 arp.contact(true,235,225,true);auto before_mode=arp.settings.arp,after_press=arp.settings.bpm;arp.contact(true,300,225,false);assert(arp.settings.arp==before_mode&&arp.settings.bpm>after_press);arp.contact(false,0,0,false);
 for(unsigned n: {0u,2u,4u}){arp.key(n,false,true);}
 arp.panic();assert(arp.set({0,0,60,2,240}));arp.key(0,true,true);arp.key(2,true,true);arp.key(4,true,true);seen_n=0;prior=0;
 for(unsigned k=0;k<80;++k){arp.render(mono.data());auto g=arp.gates();if(g&&g!=prior&&seen_n<seen.size())seen[seen_n++]=g;prior=g;}assert(seen_n>=3&&seen[0]==16&&seen[1]==4&&seen[2]==1);
 for(unsigned n: {0u,2u,4u}){arp.key(n,false,true);}
 arp.panic();assert(arp.set({0,0,60,3,240}));arp.key(0,true,true);arp.key(2,true,true);arp.key(4,true,true);seen_n=0;prior=0;
 for(unsigned k=0;k<130;++k){arp.render(mono.data());auto g=arp.gates();if(g&&g!=prior&&seen_n<seen.size())seen[seen_n++]=g;prior=g;}assert(seen_n>=5&&seen[0]==1&&seen[1]==4&&seen[2]==16&&seen[3]==4&&seen[4]==1);
 // Actual app ABI, keyboard state tracked across instrument changes.
 auto* a=vi_new();assert(a);std::array<int16_t,256> pcm{};std::array<uint16_t,76800> rgb{};uint32_t info[9]{};
 vi_poly_key(a,2,1);vi_select(a,5);vi_poly_key(a,2,1);vi_block(a,pcm.data());vi_poly_get(a,info);assert(!info[3]);
 vi_poly_key(a,2,0);vi_poly_key(a,2,1);vi_poly_key(a,4,1);vi_block(a,pcm.data());vi_poly_get(a,info);assert(info[3]==20);
 vi_cancel(a);vi_poly_key(a,2,1);vi_poly_key(a,4,1);for(unsigned k=0;k<20;++k){vi_block(a,pcm.data());for(auto v:pcm)assert(!v);}
 vi_poly_key(a,2,0);vi_poly_key(a,4,0);vi_poly_key(a,0,1);vi_block(a,pcm.data());vi_poly_get(a,info);assert(info[3]==1);
 vi_select(a,0);vi_select(a,5);vi_poly_key(a,0,1);vi_block(a,pcm.data());vi_poly_get(a,info);assert(!info[3]);vi_poly_key(a,0,0);
 // Commit queued touch controls for preset serialization without advancing samples.
 uint32_t stats0[15]{},stats1[15]{};vi_stats(a,stats0);
 vi_contact(a,1,300,30);vi_contact(a,0,0,0);
 vi_contact(a,1,300,97);vi_contact(a,0,0,0);
 vi_commit_controls(a);vi_stats(a,stats1);vi_poly_get(a,info);
 assert(stats0[6]==stats1[6]&&info[0]==5&&info[2]>80);
 const uint32_t s[]={2,1,75,0,120};assert(vi_poly_set(a,s));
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
