#include "session.hpp"
#include <iostream>
#include <thread>
#include <stdexcept>
using namespace glyph;
void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
int main(){try{
 Session s;std::array<int16_t,128> pcm{};Snapshot snap;uint32_t serial=0;
 s.touch(true,false,0,0);s.touch(true,true,100,100);s.audio(pcm.data(),pcm.size());check(s.snapshot(snap,serial)&&snap.running,"callback applies touch");
 for(unsigned i=0;i<65;++i)s.touch(true,true,120,100);
 s.audio(pcm.data(),pcm.size());for(auto x:pcm)check(x==0,"overflow fail-muted");
 s.touch(true,true,120,100);s.audio(pcm.data(),pcm.size());for(auto x:pcm)check(x==0,"held overflow suppression");
 s.touch(true,false,0,0);s.touch(true,true,120,100);s.audio(pcm.data(),pcm.size());s.snapshot(snap,serial);check(snap.running,"release rearm");
 for(int i=0;i<400;++i){s.touch(true,false,0,0);s.audio(pcm.data(),pcm.size());}
 check(s.snapshot(snap,serial)&&snap.ticks>100,"display starvation cannot block audio");
 std::atomic<bool> done{false};std::atomic<unsigned> publications{0};
 std::thread producer([&]{for(int i=0;i<10000;++i)s.audio(pcm.data(),pcm.size());done.store(true,std::memory_order_release);});
 bool coherent=true;
 while(!done.load(std::memory_order_acquire)){
  s.touch(true,false,0,0);s.touch(true,true,100,100);
  if(s.snapshot(snap,serial)){for(const auto& path:snap.strokes){coherent&=path.count<=capacity;for(unsigned i=0;i<path.count;++i)coherent&=path.points[i].x>=0&&path.points[i].x<320&&path.points[i].y>=20&&path.points[i].y<220;}++publications;}
  std::this_thread::yield();
 }
 producer.join();check(coherent,"coherent concentration");
 s.panic();s.audio(pcm.data(),pcm.size());for(auto x:pcm)check(x==0,"final panic");
 std::cout<<"PASS queue overflow, held suppression, render starvation, concurrent snapshot exchange; publications="<<publications<<" session_bytes="<<sizeof(s)<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
