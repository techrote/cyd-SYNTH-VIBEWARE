#include "board_session.hpp"
#include <cassert>
#include <climits>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numeric>
#include <set>
#include <string>
#include <vector>
using namespace phosphor;
static void le(std::ostream& f,uint32_t v,int n){while(n--){f.put(char(v&255));v>>=8;}}
static void wav(const std::string& p,const std::vector<int16_t>& a){std::ofstream f(p,std::ios::binary);f.write("RIFF",4);le(f,36+2*a.size(),4);f.write("WAVEfmt ",8);le(f,16,4);le(f,1,2);le(f,1,2);le(f,rate,4);le(f,2*rate,4);le(f,2,2);le(f,16,2);f.write("data",4);le(f,2*a.size(),4);for(auto v:a)le(f,uint16_t(v),2);assert(f.good());}
static void ppm(const std::string& p,const Engine& e){std::array<uint16_t,322> row{};std::ofstream f(p,std::ios::binary);f<<"P6\n320 240\n255\n";for(int y=0;y<240;++y){row.front()=row.back()=0xbeef;e.row(y,row.data()+1);assert(row.front()==0xbeef&&row.back()==0xbeef);for(int x=1;x<=320;++x){const auto v=row[x];f.put(char(((v>>11)&31)*255/31));f.put(char(((v>>5)&63)*255/63));f.put(char((v&31)*255/31));}}assert(f.good());}
template<class E> static void cavity(E& e){e.up();e.touch(5,120,true);e.touch(92,60,false);e.touch(236,60,false);e.touch(236,188,false);e.touch(92,188,false);e.touch(92,60,false);e.up();}
template<class E> static void erase(E& e){e.up();e.touch(315,120,true);e.touch(236,120,false);e.touch(220,120,false);e.up();}
static bool masked(const Engine& e,int x,int y){const unsigned i=unsigned(y*W+x);return (e.walls()[i/8]>>(i%8))&1u;}
static void invariants(const Engine& e){unsigned count=0;for(int y=0;y<H;++y)for(int x=0;x<W;++x)if(masked(e,x,y)){++count;assert(e.field()[y*W+x]==0&&e.echo()[y*W+x]==0);}assert(count==e.wall_count()&&count<=W*H);const auto c=e.audio_control();for(auto v:c.target)assert(v>=0&&v<=2048);}
static uint64_t outside(const Engine& e){uint64_t sum=0;for(int y=0;y<H;++y)for(int x=0;x<W;++x)if(x<23||x>59||y<10||y>42)sum+=e.field()[y*W+x];return sum;}
int main(int argc,char** argv){
 const std::string dir=argc>1?argv[1]:"cavity-media";std::filesystem::create_directories(dir);uint64_t paired=0,pixels=0;std::set<uint64_t> hashes;
 for(int scene=0;scene<6;++scene){
  Engine e,blank;Split split;e.select(scene);blank.select(scene);split.select(scene);cavity(e);cavity(blank);cavity(split);
  assert(e.resonant()&&e.wall_count()>300);invariants(e);
  for(int i=0;i<step;++i)assert(blank.sample()==0); // geometry does not invent sound
  std::vector<int16_t> pcm(rate*6);uint64_t hash=1469598103934665603ull,energy=0;int64_t sum=0;int peak=0;unsigned differingPitch=0;auto oldInc=e.audio_control().increment;
  for(int i=0;i<rate*6;++i){
   if(i==rate*3){erase(e);erase(split);}
   if(i%400==0){const int k=i/400;const int x=110+(k*7)%100,y=85+(k*11)%80;const bool down=i==0||i==rate*3;e.touch(x,y,down);split.touch(x,y,down);}
   if((i+1)%step==0)split.step_visual();
   const auto v=e.sample();assert(v==split.sample());pcm[i]=v;++paired;
   peak=std::max(peak,std::abs(int(v)));sum+=v;energy+=uint64_t(int64_t(v)*v);hash=(hash^uint16_t(v))*1099511628211ull;
   if((i+1)%step==0){
    invariants(e);assert(e.field()==split.visual().field()&&e.echo()==split.visual().echo()&&e.walls()==split.visual().walls());
    if(e.audio_control().increment!=oldInc)++differingPitch;
    std::array<uint16_t,320> a{},b{};for(int y=0;y<240;y+=4){e.row(y,a.data());split.visual().row(y,b.data());assert(a==b);pixels+=320;}
   }
   if(i==rate*4)ppm(dir+"/Cavity-"+std::to_string(scene+1)+".ppm",e);
  }
  assert(peak>100&&peak<=8192&&energy>1000000&&std::abs(double(sum)/pcm.size())<100&&differingPitch>5);assert(hashes.insert(hash).second);wav(dir+"/Cavity-"+std::to_string(scene+1)+".wav",pcm);
  e.up();e.touch(10,230,true);assert(e.frozen());auto field=e.field(),echo=e.echo();for(int i=0;i<step*6;++i)e.sample();assert(field==e.field()&&echo==e.echo());
  e.panic();for(int i=0;i<rate;++i)assert(e.sample()==0);e.touch(120,100,true);assert(!e.held());e.select(scene);e.clear();assert(!e.resonant()&&e.wall_count()==0);for(auto v:e.field())assert(v==0);for(auto v:e.echo())assert(v==0);
  std::cout<<"Cavity-"<<scene+1<<" peak="<<peak<<" dc="<<double(sum)/pcm.size()<<" pitch_frames="<<differingPitch<<" hash="<<hash<<'\n';
 }
 // Matched echo/operator ablation: only the closed geometry differs.
 unsigned audioDifferences=0,fieldDifferences=0;uint64_t freeEscape=0,cavityEscape=0;
 for(int scene=0;scene<6;++scene){
  Engine closed,free;closed.select(scene);free.select(scene);cavity(closed);free.touch(315,120,true);free.up();assert(free.resonant()&&free.wall_count()==0);
  for(int i=0;i<rate*4;++i){if(i%400==0){closed.touch(112,116,i==0);free.touch(112,116,i==0);}audioDifferences+=closed.sample()!=free.sample();if((i+1)%step==0){freeEscape+=outside(free);cavityEscape+=outside(closed);for(int k=0;k<W*H;++k)fieldDifferences+=closed.field()[k]!=free.field()[k];}}
 }
 assert(audioDifferences>rate&&fieldDifferences>10000&&freeEscape>0&&cavityEscape==0);
 // Erase opens the previously solid wall; both paint modes use the same contact lifecycle.
 Engine e;e.select(0);cavity(e);const unsigned count=e.wall_count();assert(masked(e,59,25));erase(e);assert(e.wall_count()<count&&!masked(e,59,25));
 e.touch(5,100,true);for(int i=0;i<step*5;++i)e.sample();assert(!e.held());auto walls=e.walls();e.touch(200,120,false);assert(walls==e.walls());
 e.up();e.touch(5,100,true);e.touch(300,230,false);assert(e.muted()&&!e.held());for(int i=0;i<step;++i)assert(e.sample()==0);
 for(int x:{INT_MIN,-1,320,INT_MAX}){e.select(0);e.touch(x,100,true);assert(e.muted());}
 for(int y:{INT_MIN,-1,240,INT_MAX}){e.select(0);e.touch(100,y,true);assert(e.muted());}
 e.row(100,nullptr);
 // Bounded wall saturation/erasure and the two negative-echo LAB operators.
 e.select(3);for(int y=20;y<220;y+=4){e.touch(5,y,true);e.touch(319,y,false);e.up();}assert(e.wall_count()==W*H);invariants(e);
 for(int i=0;i<rate;++i)assert(e.sample()==0);
 for(int y=20;y<220;y+=4){e.touch(315,y,true);e.touch(0,y,false);e.up();}assert(e.wall_count()==0);
 for(int t=0;t<900;++t){if(t%45==0)e.select(t%6);if(t%30==0)cavity(e);if(t%30==15)erase(e);e.touch(25+(t*73)%275,25+(t*31)%190,true);for(int i=0;i<step;++i)assert(std::abs(int(e.sample()))<=8192);invariants(e);}
 e.panic();for(int i=0;i<step;++i)assert(e.sample()==0);
 std::cout<<"PASS cavity_scenes="<<hashes.size()<<" split_pcm="<<paired<<" split_pixels="<<pixels<<" topology_pcm_diff="<<audioDifferences<<" topology_field_diff="<<fieldDifferences<<" free_escape="<<freeEscape<<" closed_escape="<<cavityEscape<<" stress_seconds=30 engine_bytes="<<sizeof(Engine)<<" split_bytes="<<sizeof(Split)<<" board_bytes="<<sizeof(BoardSession)<<'\n';
}
