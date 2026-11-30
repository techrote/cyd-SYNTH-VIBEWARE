#include "board_session.hpp"
#include "panel_work.hpp"
#include <cassert>
#include <iostream>
using namespace phosphor;
static void panel_work_test(){
 BoardSession b,reference; PanelWork work; Engine frozen;
 std::array<int16_t,128> pcm{},expected{};
 std::array<uint16_t,1280> strip{};std::array<uint16_t,320> row{};
 unsigned frames=0,finished=0,labels=0,rows=240,pcm_count=0,nonzero=0,pixel_count=0;
 uint64_t last_capture=0;
 b.poll(true,false,0,0,0);reference.poll(true,false,0,0,0);
 b.poll(true,true,10,10,0);reference.poll(true,true,10,10,0);
 b.poll(true,false,0,0,0);reference.poll(true,false,0,0,0);
 for(unsigned i=0;i<2000;++i){
  const uint64_t now=2000ull*i;
  if(i%6==0){const int x=30+int(i%250);const bool contact=i%120!=0;
   b.poll(true,contact,x,100,now);reference.poll(true,contact,x,100,now);}
  assert(b.advance(now)==reference.advance(now));
  const bool due=b.digital(now,pcm.data());assert(due==reference.digital(now,expected.data()));
  if(due){assert(pcm==expected);pcm_count+=pcm.size();for(auto v:pcm)nonzero+=v!=0;}
  unsigned ops=0;
  assert(work.step(now,[&]{
   assert(frames==finished&&now-last_capture>=66667);last_capture=now;
   b.capture();frozen=b.visual();++frames;rows=0;labels=0;
  },[&](int y,int n){
   ++ops;assert(y==int(rows)&&n==4&&labels==0);assert(b.strip(y,n,strip.data()));
   for(int j=0;j<n;++j){frozen.row(y+j,row.data());for(int x=0;x<320;++x){assert(row[x]==strip[j*320+x]);++pixel_count;}}
   rows+=n;return true;
  },[&](PanelLabel l){
   ++ops;assert(rows==240&&labels<9);
   const char* names[]={"Ember","Glacial","Orchid","Verdure","Brass","After","Freeze","Clear","Panic"};
   assert(std::strcmp(l.text,names[labels])==0);
   assert(l.x==(labels<6?int((labels*320+5)/6+2):int(4+120*(labels-6))));
   assert(l.y==(labels<6?5:225));if(++labels==9)++finished;
  }));
  assert(ops<=1);
 }
 assert(finished>=25&&pcm_count==96000&&nonzero>1000);
 PanelWork fail;unsigned calls=0;
 assert(!fail.step(66667,[]{},[&](int,int){++calls;return false;},[](PanelLabel){assert(false);}));assert(calls==1);
 std::cout<<"panel-work PASS completed="<<finished<<" pixels="<<pixel_count<<" pcm="<<pcm_count<<" nonzero="<<nonzero<<" scheduler_bytes="<<sizeof(PanelWork)<<'\n';
}
static void panic_path_test(){
 for(int start=0;start<3;++start){
  BoardSession b;std::array<int16_t,128> pcm{};
  b.poll(true,false,0,0,0);b.poll(true,true,10,10,0);b.poll(true,false,0,0,0);
  b.poll(true,true,120,100,0);b.advance(0);
  unsigned audible=0;
  for(unsigned i=0;i<8;++i){const uint64_t now=uint64_t(i)*16000/3;
   b.poll(true,true,120,100,now);b.advance(now);assert(b.digital(now,pcm.data()));
   for(auto v:pcm)audible+=v!=0;}
  assert(audible>0);
  const uint64_t now=8ull*16000/3;
  if(start==0)b.poll(true,true,160,230,now);
  else {b.poll(true,false,0,0,now);b.poll(true,true,start==1?10:100,start==1?230:10,now);}
  assert(!b.visual().muted());const auto before=b.visual().audio_control().reset;
  b.poll(true,true,280,230,now);assert(b.visual().muted());
  assert(b.visual().audio_control().reset==before+1);
  for(unsigned i=8;i<16;++i){const uint64_t t=uint64_t(i)*16000/3;
   b.poll(true,true,280,230,t);b.advance(t);assert(b.digital(t,pcm.data()));
   for(auto v:pcm)assert(v==0);}
  assert(b.visual().audio_control().reset==before+1);
  b.poll(true,true,10,10,80000);assert(b.visual().muted());
  b.poll(true,false,0,0,80000);b.poll(true,true,10,10,80000);assert(!b.visual().muted());
 }
 std::cout<<"board panic paths PASS (3 paths, 3072 exact silent samples)\n";
}
int main(){
 panic_path_test();
 panel_work_test();
 BoardSession b;DesktopSession d;
 std::array<int16_t,128> pcm{};
 std::array<uint16_t,8*320+2> strip{};
 std::array<uint16_t,320> row{};
 uint64_t now=0;unsigned count=0,nonzero=0,pixels=0;
 b.poll(true,true,10,10,now);assert(b.visual().muted());
 b.poll(true,false,0,0,now);b.poll(true,true,10,10,now);d.down(10,10);
 b.poll(true,false,0,0,now);d.up();b.poll(true,true,120,100,now);d.down(120,100);
 for(unsigned i=0;i<750;++i){
  now=(uint64_t(i)*16000)/3;
  if(i%3==0){const int x=30+int(i%250);b.poll(true,true,x,100,now);d.move(x,100);}
  assert(b.advance(now)==d.advance(now));assert(b.digital(now,pcm.data()));
  for(auto v:pcm){assert(v==d.sample());++count;nonzero+=v!=0;}
  if(i%5==0){
   b.capture();Engine frozen=b.visual();
   // The next touch may change the live field but the in-flight frame must not.
   b.poll(true,true,200,130,now);d.move(200,130);
   for(int y=0;y<240;){
    const int n=std::min(7,240-y);strip.front()=0x5555;strip[1+n*320]=0x5555;
    assert(b.strip(y,n,strip.data()+1));
    assert(strip.front()==0x5555&&strip[1+n*320]==0x5555);
    for(int j=0;j<n;++j){frozen.row(y+j,row.data());for(int x=0;x<320;++x){assert(row[x]==strip[1+j*320+x]);++pixels;}}
    y+=n;
   }
  }
 }
 assert(nonzero>80000);assert(!b.strip(-1,1,strip.data())&&!b.strip(239,2,strip.data())&&!b.strip(0,9,strip.data())&&!b.strip(0,1,nullptr));
 now+=70000;b.advance(now);assert(b.visual().muted());assert(b.digital(now,pcm.data()));for(auto v:pcm)assert(v==0);
 b.poll(true,true,10,10,now);assert(b.visual().muted());b.poll(true,false,0,0,now);b.poll(true,true,10,10,now);assert(!b.visual().muted());
 b.poll(false,true,0,0,now);assert(b.visual().muted());
 b.poll(true,false,0,0,now);b.poll(true,true,10,10,now);assert(!b.visual().muted());
 now+=20000;assert(b.digital(now,pcm.data()));assert(b.visual().muted());for(auto v:pcm)assert(v==0);
 std::cout<<"board PASS pcm="<<count<<" nonzero="<<nonzero<<" pixels="<<pixels<<" session_bytes="<<sizeof(BoardSession)<<'\n';
}
