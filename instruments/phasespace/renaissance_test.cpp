#include "core.hpp"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>
using namespace phase;
static unsigned checks=0;
static void check(bool ok,const char* what){++checks;if(!ok){std::fprintf(stderr,"FAIL %s\n",what);std::exit(1);}}
static void le(std::ofstream &f,uint32_t n,unsigned bytes){for(unsigned i=0;i<bytes;++i)f.put(char(n>>(8*i)));}
static void wav(const std::string &path,const std::vector<int16_t> &pcm){std::ofstream f(path,std::ios::binary);f.write("RIFF",4);le(f,36+unsigned(pcm.size()*2),4);f.write("WAVEfmt ",8);le(f,16,4);le(f,1,2);le(f,1,2);le(f,rate,4);le(f,rate*2,4);le(f,2,2);le(f,16,2);f.write("data",4);le(f,unsigned(pcm.size()*2),4);for(auto v:pcm)le(f,uint16_t(v),2);check(f.good(),"write WAV");}
static double phaseDistance(const Engine &e){auto d=e.dynamics();uint64_t offset=d.b-d.a;return double(std::min<uint64_t>(offset,4294967296ull-offset))/4294967296.0;}
int main(int argc,char**argv){
 Surface s;s.touch(true,240,230);s.touch(true,160,12);s.touch(false,0,0);check(s.c.topology==3&&!s.c.gate&&!s.c.alt,"M drag top enters phase memory without note");
 for(unsigned preset=0;preset<6;++preset){s.c.preset=preset;s.heartbeat();check(Control::decode(s.c.pack()).topology==3,"topology packed with every scene");}
 s.touch(true,240,230);s.touch(false,0,0);check(s.c.alt&&s.c.topology==3,"M tap changes basin shape");
 Engine attracted,repelled;Control ca;ca.gate=true;ca.topology=3;ca.preset=5;ca.x=100;ca.y=0;Control cr=ca;cr.y=207;std::array<int16_t,block> a{},b{},c{};
 for(unsigned i=0;i<500;++i){++ca.seq;++cr.seq;attracted.render(ca.pack(),a.data(),block);repelled.render(cr.pack(),b.data(),block);}
 check(phaseDistance(attracted)<0.15,"attraction phase-locks");check(phaseDistance(repelled)>0.35,"repulsion selects opposed orbit");
 std::printf("Phase separation: attraction %.6f turns; repulsion %.6f turns\n",phaseDistance(attracted),phaseDistance(repelled));
 unsigned changed=0;std::vector<int16_t> pcm;
 for(unsigned patch=0;patch<6;++patch){Engine e,split,ordinary;Control ctl;ctl.topology=3;ctl.preset=patch;ctl.gate=true;Points points;Trace trace;
  for(unsigned i=0;i<1800;++i){ctl.x=(i*7)%320;ctl.y=(i/120)%2?207:0;ctl.alt=(i/300)%2;ctl.quant=(i/500)%2;++ctl.seq;
   e.render(ctl.pack(),a.data(),block,&points);split.render(ctl.pack(),b.data(),17);split.render(ctl.pack(),b.data()+17,block-17);auto old=ctl;old.topology=0;ordinary.render(old.pack(),c.data(),block);check(a==b,"phase basin partition exact");
   const auto d=e.dynamics();check(std::isfinite(d.force)&&std::isfinite(d.memory)&&std::abs(d.force)<1&&std::abs(d.memory)<=1,"bounded field memory");
   for(unsigned j=0;j<block;++j){check(std::abs(int(a[j]))<=7800,"PCM headroom");changed+=a[j]!=c[j];}
   trace.drain(points);if(patch==5)pcm.insert(pcm.end(),a.begin(),a.end());
   if(argc>1&&i==950){std::ofstream f(std::string(argv[1])+"/phase-basin-"+std::to_string(patch)+".ppm",std::ios::binary);f<<"P6\n320 240\n255\n";std::array<uint16_t,320> line{};for(unsigned y=0;y<240;++y){trace.row(ctl,y,line.data());for(auto p:line){f.put(char((p>>11)*255/31));f.put(char(((p>>5)&63)*255/63));f.put(char((p&31)*255/31));}}check(f.good(),"write phase frame");}
  }
  ctl.panic=true;e.render(ctl.pack(),a.data(),block);check(std::all_of(a.begin(),a.end(),[](int16_t v){return v==0;}),"phase basin panic exact zero");check(e.dynamics().memory==0&&e.dynamics().force==0,"panic clears force memory");
 }
 check(changed>100000,"basin changes actual sound");if(argc>1)wav(std::string(argv[1])+"/phase-basin-performance.wav",pcm);
 check(sizeof(Engine)<4096,"bounded engine size");std::printf("PASS %u phase-basin checks, %u changed samples; Engine=%zu bytes\n",checks,changed,sizeof(Engine));
}
