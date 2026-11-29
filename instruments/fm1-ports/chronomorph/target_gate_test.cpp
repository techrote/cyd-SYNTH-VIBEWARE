#include "runtime.hpp"
#include "target_gate.hpp"
#include <cassert>
#include <cstdio>
using namespace chronocyd;
struct Harness {
 Engine e;Touch t;unsigned emergencyCount=0,events=0;bool refuse=false;
 void emergency(){++emergencyCount;e.stop();t.cancel();}
 bool send(bool d,int x,int y,uint32_t){if(refuse)return false;++events;t.input(e,d,x,y);return true;}
};
// Use the actual SPSC input and audio runtime, not the synchronous harness.
static void queueRecovery(){
 TargetGate g; Input in; Runtime rt; uint32_t now=0;
 auto poll=[&](bool boot,bool down=false,int x=170,int y=220){g.poll(in,boot,down,x,y,now+=12,false);};
 auto pump=[&](){rt.pump(in,now);};
 for(int i=0;i<3;++i){poll(false);pump();}
 for(int i=0;i<3;++i){poll(true);pump();}
 assert(g.armed&&rt.inhibited);
 poll(false);pump();poll(false,true);pump();assert(rt.engine.playing);
 poll(false);pump();assert(!rt.touch.held);
 // Idle polls must not create queue work or stop the running composition,
 // even if the consumer temporarily does not pump the control queue.
 for(int i=0;i<2000;++i)poll(false);
 assert(in.fault.load()==0);
 assert(in.q.head.load()==in.q.tail.load());
 std::array<int16_t,24000> pcm{};rt.render(in,now,pcm.data(),pcm.size());
 assert(rt.engine.playing);
 assert(std::any_of(pcm.begin(),pcm.end(),[](int16_t v){return v!=0;}));
 // A real release rejected at capacity must inhibit new contact until
 // a subsequent successful release; don't mistake a held finger for a tap.
 for(int i=0;i<31;++i)poll(false,true,100,70);
 assert(in.fault.load()==0);
 poll(false);assert(in.fault.load()!=0&&g.awaitRelease);
 pump();assert(!rt.engine.playing&&rt.inhibited);
 poll(false,true);pump();assert(!rt.engine.playing&&rt.inhibited);
 rt.render(in,now,pcm.data(),pcm.size());
 assert(std::all_of(pcm.begin(),pcm.end(),[](int16_t v){return v==0;}));
 poll(false);pump();assert(!rt.inhibited);
 poll(false,true);pump();assert(rt.engine.playing);
 std::puts("PASS actual queue: 2000 idle polls, active PCM, rejected release, held-contact suppression, silence, fresh restart");
}
int main(){
 TargetGate g;Harness h;uint32_t now=0;
 auto poll=[&](bool b,bool d=false,int x=170,int y=220,bool f=false){g.poll(h,b,d,x,y,now+=12,f);};
 for(int i=0;i<9;++i)poll(true,true);
 assert(!g.armed&&!h.e.playing&&h.events==0);
 for(int i=0;i<3;++i)poll(false,true);
 for(int i=0;i<3;++i)poll(true,true);
 assert(g.armed&&g.awaitRelease&&h.emergencyCount==1);
 for(int i=0;i<9;++i)poll(true,true);
 assert(!h.e.playing&&h.events==0);
 poll(false);poll(false,true);assert(h.e.playing);
 poll(false);poll(false,true,300,220);assert(!h.e.playing&&g.awaitRelease);
 poll(false,true);assert(!h.e.playing);
 h.refuse=true;poll(false);assert(g.awaitRelease);h.refuse=false;poll(false);poll(false,true);assert(h.e.playing);
 for(int i=0;i<3;++i)poll(true,true);
 assert(!g.armed&&!h.e.playing);
 for(int i=0;i<3;++i)poll(false);
 for(int i=0;i<3;++i)poll(true);
 poll(false);poll(false,true);assert(h.e.playing);
 poll(false,true,170,220,true);assert(!g.armed&&!h.e.playing);
 assert(dacWord(0)==0x8000&&dacWord(-32768)==0x4000&&dacWord(32767)==0xbf00);
 for(int v=-32768;v<32767;++v)assert(dacWord(int16_t(v))<=dacWord(int16_t(v+1)));
 queueRecovery();
 std::printf("PASS boot-held refusal, release-to-arm, panic, refused release, disarm, fault and 65535 adjacent DAC pairs; Gate=%zu B\n",sizeof(TargetGate));
}
