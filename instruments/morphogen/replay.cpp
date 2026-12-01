#include "core.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
namespace {
void require(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
void le16(std::ostream& o,uint16_t x){o.put(char(x));o.put(char(x>>8));}
void le32(std::ostream& o,uint32_t x){le16(o,uint16_t(x));le16(o,uint16_t(x>>16));}
void wav(const std::filesystem::path& p,const std::vector<int16_t>& pcm){
 std::ofstream o(p,std::ios::binary);require(bool(o),"WAV open");o.write("RIFF",4);le32(o,uint32_t(36+pcm.size()*2));o.write("WAVEfmt ",8);le32(o,16);le16(o,1);le16(o,1);le32(o,morphogen::rate);le32(o,morphogen::rate*2);le16(o,2);le16(o,16);o.write("data",4);le32(o,uint32_t(pcm.size()*2));for(auto x:pcm)le16(o,uint16_t(x));require(bool(o),"WAV write");
}
uint64_t frame(const morphogen::Snapshot& s,const std::filesystem::path& p={}){
 morphogen::Panel panel;panel.capture(s);std::array<uint16_t,320> row{};std::ofstream o;
 if(!p.empty()){o.open(p,std::ios::binary);require(bool(o),"PPM open");o<<"P6\n320 240\n255\n";}
 uint64_t hash=1469598103934665603ull;
 for(int y=0;y<240;++y){require(panel.row(y,row.data()),"panel row");for(auto c:row){hash^=c;hash*=1099511628211ull;if(o){o.put(char(((c>>11)&31)*255/31));o.put(char(((c>>5)&63)*255/63));o.put(char((c&31)*255/31));}}}
 return hash;
}
void intervention(morphogen::Engine& e,unsigned block){
 if(block==0)e.touch(true,false,0,0);
 if(block<150)e.touch(true,true,24+int(block%33)*8,44+int(block%17)*8);
 if(block==150)e.touch(true,false,0,0);
 if(block==220){e.touch(true,true,100,230);e.touch(true,false,0,0);}
 if(block>=225&&block<270)e.touch(true,true,160+int(block%7)*8,70+int(block%11)*8);
 if(block==270)e.touch(true,false,0,0);
 if(block==330){e.touch(true,true,190,230);e.touch(true,false,0,0);}
 if(block>=335&&block<380)e.touch(true,true,48+int(block%23)*8,50+int(block%19)*8);
 if(block==380)e.touch(true,false,0,0);
}
}
int main(int argc,char** argv){try{
 std::filesystem::path output;if(argc==3&&std::string(argv[1])=="--media"){output=argv[2];std::filesystem::create_directories(output);}else require(argc==1,"usage: replay [--media directory]");
 std::array<int16_t,200> pcm{},split{};uint64_t combined=0;
 {
  morphogen::Engine safety;
  safety.touch(true,true,100,100);safety.render(pcm.data(),pcm.size());
  safety.touch(true,true,290,230);safety.render(pcm.data(),pcm.size());
  for(auto sample:pcm)require(sample==0,"held drag into panic is silent");
  safety.touch(true,true,120,120);safety.render(pcm.data(),pcm.size());
  for(auto sample:pcm)require(sample==0,"held drag cannot restart panic");
  require(!safety.snapshot().running&&!safety.snapshot().contact,"dragged panic clears contact");
 }

 for(unsigned scene=0;scene<morphogen::scenes.size();++scene){
  morphogen::Engine a,b;a.reset(scene,1234);b.reset(scene,1234);std::vector<int16_t> media;media.reserve(144000);
  int min=32767,max=-32768;int64_t sum=0;long double square=0;unsigned clipped=0,nonzero=0;
  const auto initialHash=frame(a.snapshot());
  for(unsigned n=0;n<720;++n){
   intervention(a,n);intervention(b,n);a.render(pcm.data(),pcm.size());
   size_t offset=0;while(offset<split.size()){const size_t count=std::min(split.size()-offset,size_t(1+(n+offset*7)%79));b.render(split.data()+offset,count);offset+=count;}
   require(pcm==split,"sample partition invariance");require(a.invariant()&&b.invariant(),"chemical invariant");
   for(auto s:pcm){min=std::min(min,int(s));max=std::max(max,int(s));sum+=s;square+=int64_t(s)*s;clipped+=std::abs(int(s))>=26000;nonzero+=s!=0;media.push_back(s);}
  }
  require(a.snapshot().reagent==b.snapshot().reagent,"partition field invariance");
  const auto hash=frame(a.snapshot(),output.empty()?std::filesystem::path{}:output/(std::string(morphogen::scenes[scene].name)+".ppm"));
  require(hash!=initialHash,"field evolves");require(nonzero>50000,"scene must produce meaningful PCM");require(clipped==0,"gain headroom");
  require(std::abs(double(sum)/media.size())<160,"DC mean bound");
  if(!output.empty())wav(output/(std::string(morphogen::scenes[scene].name)+".wav"),media);
  combined^=hash;
  std::cout<<"scene="<<scene<<" pcm="<<media.size()<<" min="<<min<<" max="<<max<<" mean="<<double(sum)/media.size()<<" rms="<<std::sqrt(double(square/media.size()))<<" frame="<<hash<<" steps="<<a.snapshot().steps<<'\n';
  a.panic();for(unsigned n=0;n<20;++n){a.touch(true,true,100,100);a.render(pcm.data(),pcm.size());for(auto s:pcm)require(s==0,"held panic restart forbidden");}
  a.touch(true,false,0,0);a.touch(true,true,100,100);a.render(pcm.data(),pcm.size());require(a.snapshot().running,"release rearms");
  a.touch(false,true,100,100);a.render(pcm.data(),pcm.size());for(auto s:pcm)require(s==0,"invalid contact panic");
  a.touch(true,false,0,0);a.touch(true,true,100,100);for(unsigned n=0;n<16;++n)a.render(pcm.data(),pcm.size());require(!a.snapshot().running&&!a.snapshot().contact,"sample-clock touch lease");
 }
 morphogen::Engine control,untouched;control.touch(true,true,120,230);
 require(!control.snapshot().contact,"toolbar is not chemical contact");
 for(unsigned n=0;n<10;++n){control.render(pcm.data(),pcm.size());untouched.render(split.data(),split.size());}
 require(control.snapshot().reagent==untouched.snapshot().reagent,"toolbar does not inject chemistry");
 morphogen::Engine a,b;uint32_t rng=7;std::array<uint16_t,320> row{};morphogen::Panel panel;
 for(unsigned n=0;n<14400;++n){
  if(n%96==0){const auto scene=(n/96)%6;a.select(scene);b.select(scene);a.touch(true,false,0,0);b.touch(true,false,0,0);}
  rng=rng*1664525u+1013904223u;
  const int x=int(rng%512)-96,y=int((rng>>16)%360)-50;
  a.touch(true,true,x,y);b.touch(true,true,x,y);a.render(pcm.data(),pcm.size());b.render(split.data(),split.size());require(pcm==split,"stress replay");require(a.invariant(),"long-run invariant");
  if(n%100==0){const auto before=a.snapshot();panel.capture(before);for(int y=0;y<240;++y)require(panel.row(y,row.data()),"render stress");require(a.snapshot().reagent==before.reagent,"render is read-only");}
 }
 a.touch(true,false,0,0);a.touch(true,true,std::numeric_limits<int>::min(),std::numeric_limits<int>::max());a.render(pcm.data(),200);for(auto s:pcm)require(s==0,"extreme touch panic");
 require(!panel.row(-1,row.data())&&!panel.row(240,row.data())&&!panel.row(0,nullptr),"invalid strips rejected");
 std::cout<<"PASS MORPHOGEN six scenes, partition replay, panic, malformed touch, lease, 120 s stress; core_bytes="<<sizeof(a)<<" snapshot_bytes="<<sizeof(morphogen::Snapshot)<<" media_hash="<<combined<<'\n';
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
