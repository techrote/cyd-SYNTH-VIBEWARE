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
static void digitalCadence(){
 DigitalSession s;uint32_t us=0xfffffff0u,ms=0; s.begin(us);
 auto step=[&](uint32_t d){us+=d;return s.service(us,ms);};
 auto poll=[&](bool boot,bool down=false,int x=170,int y=220){
  ms+=12;s.poll(boot,down,x,y,ms);assert(step(12000)==288);
 };
 for(int i=0;i<3;++i)poll(false);
 for(int i=0;i<3;++i)poll(true);
 assert(s.gate.armed&&!s.runtime.engine.playing);
 poll(false);poll(false,true);poll(false);
 assert(s.runtime.engine.playing);
 Engine expected=s.runtime.engine;uint32_t fraction=0;unsigned total=0;
 const uint32_t gaps[]={17,41,1001,12345,32000,11,999,24999};
 // Advance the actual engine independently with exactly the expected samples.
 // Different render partitions must preserve state and peak.
 for(int k=0;k<80;++k)for(auto d:gaps){
  const unsigned n=(d*rate+fraction)/1000000u;fraction=(d*rate+fraction)%1000000u;
  unsigned peak=0;for(unsigned i=0;i<n;++i){int v=expected.sample();peak=std::max(peak,unsigned(v<0?-v:v));}
  assert(step(d)==n&&s.peak==peak);total+=n;
  assert(s.runtime.engine.master==expected.master&&s.runtime.engine.rng==expected.rng);
  for(unsigned i=0;i<3;++i){const auto& a=s.runtime.engine.lane[i];const auto& b=expected.lane[i];assert(a.clock==b.clock&&a.phase==b.phase&&a.ticks==b.ticks&&a.env==b.env);}
 }
 poll(false,true,300,220);assert(!s.runtime.engine.playing&&s.peak==0);
 poll(false,true);assert(!s.runtime.engine.playing&&s.peak==0);
 poll(false);poll(false,true);assert(s.runtime.engine.playing);
 assert(step(32000)==768);assert(step(32001)==0);
 assert(s.fault&&!s.gate.armed&&!s.runtime.engine.playing&&s.peak==0);
 s.poll(false,false,0,0,ms);s.poll(true,true,170,220,ms);
 assert(step(12000)==0&&!s.runtime.engine.playing&&!s.gate.armed);
 std::printf("PASS digital cadence: %u matched samples, wrap, panic, held-contact inhibition, recovery, 32ms bound and latched stall\n",total);
}
int main(){
 digitalCadence();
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
