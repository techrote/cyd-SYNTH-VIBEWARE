#include "core.hpp"
#include <array>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>
using namespace gridseq;
static unsigned checks=0;
static void check(bool ok,const char* what){++checks;if(!ok){std::fprintf(stderr,"FAIL %s\n",what);std::exit(1);}}
static void le(std::ofstream &f,uint32_t n,unsigned bytes){for(unsigned i=0;i<bytes;++i)f.put(char(n>>(8*i)));}
static void wav(const std::string &path,const std::vector<int16_t> &pcm){std::ofstream f(path,std::ios::binary);f.write("RIFF",4);le(f,36+unsigned(pcm.size()*2),4);f.write("WAVEfmt ",8);le(f,16,4);le(f,1,2);le(f,1,2);le(f,rate,4);le(f,rate*2,4);le(f,2,2);le(f,16,2);f.write("data",4);le(f,unsigned(pcm.size()*2),4);for(auto v:pcm)le(f,uint16_t(v),2);check(f.good(),"write WAV");}
int main(int argc,char**argv){
 Surface surface;const auto masks=surface.c.masks;const auto divs=surface.c.divs;
 surface.touch(true,35,53);surface.touch(true,60,30);surface.touch(true,319,30);surface.touch(false,0,0);
 check(surface.c.timeField[0]==0xaaaaaaaau,"paint fast channel");check(surface.c.masks==masks&&surface.c.divs==divs,"time painting preserves notes and ratio");
 surface.touch(true,35,53);surface.touch(true,60,60);surface.touch(true,319,60);surface.touch(false,0,0);check(surface.c.timeField[0]==0x55555555u,"paint slow basin");
 surface.touch(true,35,53);surface.touch(true,60,46);surface.touch(true,319,46);surface.touch(false,0,0);check(surface.c.timeField[0]==0,"erase time field");
 surface.touch(true,35,53);surface.touch(true,35,53);surface.touch(false,0,0);check(surface.c.divs[0]==5,"tap ratio remains single action");
 surface.touch(true,35,53);surface.touch(true,60,30);surface.touch(true,300,230);surface.touch(true,319,30);check(!surface.c.play,"drag panic");const auto frozen=surface.c.timeField;surface.touch(true,60,60);check(surface.c.timeField==frozen,"held panic blocks time changes");surface.touch(false,0,0);
 Exchange exchange;Control c;c.timeField={0xaaaaaaaau,0x55555555u,0xffffffffu,0x12121212u};exchange.publish(c);Control decoded;check(exchange.read(decoded),"coherent field read");check(decoded.timeField==std::array<uint32_t,4>{0xaaaaaaaau,0x55555555u,0,0x12121212u},"reserved cells normalize");
 Engine local,split,plain;Control live,neutral;live.play=true;live.masks.fill(65535);live.bpm=137;neutral=live;
 std::array<unsigned,tracks> ph{},step{};std::array<uint64_t,tracks> events{1,1,1,1};std::atomic<uint32_t> telemetry{0};std::array<int16_t,block> a{},b{},d{};std::vector<int16_t> altered,baseline;unsigned differing=0;
 for(unsigned n=0;n<1800;++n){
  ++live.seq;neutral.seq=live.seq;
  if(n==137)live.timeField={0x55550000u,0xaaa000u,0x55555u,0x2aaau};
  if(n==633){live.timeField={0xaaaaaaaa,0x555555u,0x52525u,0x2222u};live.bpm=neutral.bpm=89;}
  if(n==1117){live.timeField={0x12312312u,0xaaaaaau,0x55555u,0x3333u};live.divs=neutral.divs={8,3,6,2};}
  local.render(live,a.data(),block,&telemetry);split.render(live,b.data(),37);split.render(live,b.data()+37,block-37);plain.render(neutral,d.data(),block);check(a==b,"field partition PCM");
  for(unsigned j=0;j<block;++j){for(unsigned t=0;t<tracks;++t){const unsigned force=(live.timeField[t]>>(2*step[t]))&3u;ph[t]+=live.bpm*live.divs[t]*(force==1?1u:force==2?4u:2u);if(ph[t]>=2*denom){ph[t]-=2*denom;step[t]=(step[t]+1)%lengths[t];++events[t];}}check(std::abs(int(a[j]))<=12000,"field PCM headroom");differing+=a[j]!=d[j];}
  check(local.steps()==step&&local.events()==events,"independent sample clock integral");const auto word=telemetry.load();for(unsigned t=0;t<tracks;++t)check(((word>>(17+3*t))&7u)==ph[t]*8/(2*denom),"actual fractional clock snapshot");
  altered.insert(altered.end(),a.begin(),a.end());baseline.insert(baseline.end(),d.begin(),d.end());
 }
 check(differing>10000&&local.events()!=plain.events(),"time field changes causal music");
 if(argc>1){std::string path=argv[1];wav(path+"/time-field.wav",altered);wav(path+"/time-neutral.wav",baseline);std::ofstream f(path+"/time-field.ppm",std::ios::binary);f<<"P6\n320 240\n255\n";std::array<uint16_t,320> line{};for(unsigned y=0;y<240;++y){row(live,telemetry.load(),y,line.data());for(auto p:line){f.put(char((p>>11)*255/31));f.put(char(((p>>5)&63)*255/63));f.put(char((p&31)*255/31));}}check(f.good(),"write PPM");}
 live.play=false;++live.epoch;++live.seq;local.render(live,a.data(),block);check(std::all_of(a.begin(),a.end(),[](int16_t v){return v==0;}),"time field panic silence");
 // Scene recall removes previous spatial clock painting, preserving the original scene contract.
 surface.c.timeField.fill(0xaaaaaaaa);surface.touch(true,100,10);surface.touch(false,0,0);check(surface.c.timeField==Control{}.timeField,"scene clears field");
 std::printf("PASS %u checks, %u/%zu changed samples; time-field Engine=%zu Control=%zu Surface=%zu Exchange=%zu bytes\n",checks,differing,altered.size(),sizeof(Engine),sizeof(Control),sizeof(Surface),sizeof(Exchange));
}
