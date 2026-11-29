#include "core.hpp"
#include "candidate.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <vector>
using Clock=std::chrono::steady_clock;
using U=std::uint64_t;
static volatile U witness=0;
static void summary(const char* tag,std::vector<U> v){
 std::sort(v.begin(),v.end());
 auto q=[&](unsigned p){return v[(v.size()*p+99)/100-1];};
 std::printf("%s n=%zu p50=%llu p95=%llu p99=%llu max=%llu ns\n",tag,v.size(),(unsigned long long)q(50),(unsigned long long)q(95),(unsigned long long)q(99),(unsigned long long)v.back());
}
int main(){
 std::vector<membrane::Snapshot> snapshots;
 std::array<std::int16_t,128> a{},b{};
 U pcm=0,pixels=0;
 for(unsigned scene=0;scene<6;++scene)for(bool rub:{false,true}){
  membrane::Engine e;candidate::Engine f;
  e.select(scene);f.select(scene);
  e.touch(true,false,0,0);f.touch(true,false,0,0);
  if(rub){int x=(2*scene+1)*320/12;e.touch(true,true,x,10);f.touch(true,true,x,10);e.touch(true,false,0,0);f.touch(true,false,0,0);}
  for(int j=0;j<128;++j){
   bool down=j%41<35;int x=20+j*71%280,y=30+j*43%180;
   e.touch(true,down,x,y);f.touch(true,down,x,y);
   e.render(a.data(),128);f.render(b.data(),128);assert(a==b);pcm+=128;
   auto s=e.snapshot();auto t=f.snapshot();assert(s.displacement==t.displacement&&s.px==t.px&&s.py==t.py&&s.scene==t.scene&&s.contact==t.contact&&s.rub==t.rub);
   snapshots.push_back(s);
  }
 }
 membrane::Panel p;candidate::Panel q;
 std::array<std::uint16_t,322> x{},y{};
 std::vector<U> orig,opt;
 for(std::size_t i=0;i<snapshots.size();++i){
  const auto& s=snapshots[i];candidate::Snapshot t{s.displacement,s.px,s.py,s.scene,s.contact,s.rub};
  auto measure=[&](auto& panel,const auto& state,auto& dst){auto start=Clock::now();panel.capture(state);auto end=Clock::now();dst.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(end-start).count());};
  // Alternate order to avoid systematically favoring a warmed instruction cache.
  if(i%2){measure(q,t,opt);measure(p,s,orig);}else{measure(p,s,orig);measure(q,t,opt);}
  for(int row=0;row<240;++row){x.front()=x.back()=y.front()=y.back()=0xbeef;assert(p.row(row,x.data()+1)&&q.row(row,y.data()+1));assert(x==y&&x.front()==0xbeef&&x.back()==0xbeef);pixels+=320;witness+=x[1+row%320];}
 }
 assert(pcm==196608&&pixels==117964800&&sizeof(p)==sizeof(q));
 std::printf("PASS snapshots=%zu PCM=%llu pixels=%llu panel=%zu candidate=%zu witness=%llu\n",snapshots.size(),(unsigned long long)pcm,(unsigned long long)pixels,sizeof(p),sizeof(q),(unsigned long long)witness);
 summary("original capture",orig);summary("hoisted capture",opt);
}
