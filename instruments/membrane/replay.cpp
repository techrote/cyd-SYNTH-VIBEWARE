#include "core.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>
using namespace membrane;
static void le(std::ostream& o,uint32_t n,int bytes){for(int i=0;i<bytes;++i)o.put(char(n>>(8*i)));}
static void wav(const std::string& path,const std::vector<int16_t>& pcm){
 std::ofstream o(path,std::ios::binary);o.write("RIFF",4);le(o,36+2*pcm.size(),4);o.write("WAVEfmt ",8);le(o,16,4);le(o,1,2);le(o,1,2);le(o,rate,4);le(o,rate*2,4);le(o,2,2);le(o,16,2);o.write("data",4);le(o,2*pcm.size(),4);for(auto s:pcm)le(o,uint16_t(s),2);assert(o.good());
}
static void ppm(const std::string& path,const Snapshot& s){
 Panel p;p.capture(s);std::array<uint16_t,width> row{};std::ofstream o(path,std::ios::binary);o<<"P6\n320 240\n255\n";
 for(int y=0;y<height;++y){assert(p.row(y,row.data()));for(auto c:row){o.put(char(((c>>11)&31)*255/31));o.put(char(((c>>5)&63)*255/63));o.put(char((c&31)*255/31));}}assert(o.good());assert(!p.row(-1,row.data())&&!p.row(height,row.data()));
}
static uint64_t hash(const std::vector<int16_t>& a){uint64_t h=1469598103934665603ull;for(auto v:a){h^=uint16_t(v);h*=1099511628211ull;}return h;}
// Exact M2R noncontracted native baseline, not a tolerance waiver.
static constexpr uint64_t strikeHash[]={4535549118983122368ull,2806442521568883401ull,17165806519630426554ull,915719934381502135ull,4449139290665207981ull,12501608519179366991ull};
static constexpr uint64_t rubHash[]={14358389189172173922ull,4374702977982764994ull,12467215102858253333ull,7380251499117149068ull,2856982693524147960ull,4513977574646770351ull};
int main(int argc,char** argv){
 const std::string dir=argc>1?argv[1]:".";std::set<uint64_t> signatures;unsigned long long compared=0,pixels=0;
 for(unsigned scene=0;scene<materials.size();++scene){
  Engine a,b;a.select(scene);b.select(scene);a.touch(true,false,0,0);b.touch(true,false,0,0);
  std::vector<int16_t> pcm(rate*4),other(rate*4);Snapshot witness{};unsigned nonzero=0;int peak=0;
  for(unsigned pos=0;pos<pcm.size();pos+=120){
   const unsigned k=pos/120;const bool down=(k<110)||(k>=220&&k<340)||(k>=480&&k<560);
   const int x=22+int(k*7%270),y=35+int(k*3%165);
   a.touch(true,down,x,y);b.touch(true,down,x,y);
   a.render(pcm.data()+pos,120);b.render(other.data()+pos,17);b.render(other.data()+pos+17,103);
   if(k==270)witness=a.snapshot();
  }
  assert(pcm==other);compared+=pcm.size();for(auto v:pcm){nonzero+=v!=0;peak=std::max(peak,std::abs(int(v)));}
  assert(nonzero>10000&&peak>100&&peak<=23592);assert(hash(pcm)==strikeHash[scene]);assert(signatures.insert(hash(pcm)).second);
  Panel p,q;p.capture(witness);q.capture(b.snapshot());std::array<uint16_t,width+2> row{},end{};row.front()=row.back()=0xabcd;unsigned difference=0;
  for(int y=0;y<height;++y){assert(p.row(y,row.data()+1)&&q.row(y,end.data()+1));assert(row.front()==0xabcd&&row.back()==0xabcd);for(int x=1;x<=width;++x)difference+=row[x]!=end[x];pixels+=width;}
  assert(difference>1000);wav(dir+"/"+materials[scene].name+".wav",pcm);ppm(dir+"/"+materials[scene].name+".ppm",witness);
  std::cout<<materials[scene].name<<" peak="<<peak<<" nonzero="<<nonzero<<" changed_pixels="<<difference<<" hash="<<hash(pcm)<<'\n';
 }
 Engine e;std::array<int16_t,rate> pcm{};e.touch(true,false,0,0);e.touch(true,true,101,99);e.render(pcm.data(),rate/4);assert(!e.snapshot().contact);
 e.touch(true,true,200,100);assert(!e.snapshot().contact);e.touch(true,false,0,0);e.touch(true,true,200,100);assert(e.snapshot().contact);
 e.touch(false,true,200,100);assert(!e.snapshot().contact);e.touch(true,true,210,110);assert(!e.snapshot().contact);
 e.touch(true,false,0,0);e.touch(true,true,210,110);assert(e.snapshot().contact);e.panic();e.render(pcm.data(),pcm.size());assert(std::all_of(pcm.begin(),pcm.end(),[](auto v){return v==0;}));
 e.touch(true,true,210,110);e.render(pcm.data(),pcm.size());assert(std::all_of(pcm.begin(),pcm.end(),[](auto v){return v==0;}));
 e.touch(true,false,0,0);e.touch(true,true,210,110);e.touch(true,true,-1,110);assert(!e.snapshot().contact);
 e.touch(true,false,0,0);e.touch(true,true,110,235);e.render(pcm.data(),pcm.size());assert(std::all_of(pcm.begin(),pcm.end(),[](auto v){return v==0;}));
 // Same gesture at symmetric versus asymmetric pickup location must differ audibly.
 Engine left,right;left.touch(true,false,0,0);right.touch(true,false,0,0);left.touch(true,true,48,90);right.touch(true,true,170,115);
 unsigned diff=0;for(int i=0;i<rate;++i)diff+=left.sample()!=right.sample();assert(diff>1000);
 // Repeated maximum-rate gesture changes, followed by decay to silence and panic.
 e.select(1);e.touch(true,false,0,0);for(int i=0;i<rate*30;++i){if(i%192==0)e.touch(true,true,20+(i/192*71)%280,30+(i/192*43)%180);assert(std::abs(int(e.sample()))<=23592);}e.panic();assert(e.sample()==0);
 std::cout<<"PASS scenes="<<signatures.size()<<" pcm_exact="<<compared<<" checked_pixels="<<pixels<<" location_diff="<<diff<<" engine_bytes="<<sizeof(Engine)<<" panel_bytes="<<sizeof(Panel)<<'\n';
 // Sustained friction mode: exact block partition, meaningful late excitation and spatial variation.
 std::set<uint64_t> rubSignatures;unsigned rubCount=0;
 for(unsigned scene=0;scene<materials.size();++scene){
  Engine a,b,c;for(auto* q:{&a,&b,&c}){q->select(scene);q->touch(true,false,0,0);q->touch(true,true,int((2*scene+1)*width/12),10);assert(q->snapshot().rub);q->touch(true,false,0,0);}
  std::vector<int16_t> sound(rate*4),split(rate*4);Snapshot witness{};int peak=0;uint64_t stationary=0,energy=0,tail=0;unsigned spatial=0;
  for(unsigned pos=0;pos<sound.size();pos+=120){
   const unsigned k=pos/120;const bool down=k<600;const int x=k<400?100:100+int((k-400)*7%180),y=110;
   a.touch(true,down,x,y);b.touch(true,down,x,y);c.touch(true,down,170,145);
   a.render(sound.data()+pos,120);b.render(split.data()+pos,17);b.render(split.data()+pos+17,103);
   for(unsigned j=0;j<120;++j){const int v=sound[pos+j];peak=std::max(peak,std::abs(v));spatial+=v!=c.sample();if(k>=200&&k<400)stationary+=uint64_t(v*v);if(k>=400&&k<600)energy+=uint64_t(v*v);if(k>=750)tail+=uint64_t(v*v);}
   if(k==550)witness=a.snapshot();
  }
  assert(sound==split&&peak>100&&peak<=23592&&stationary>24000&&energy>24000&&energy>4*tail&&spatial>10000);assert(hash(sound)==rubHash[scene]);assert(rubSignatures.insert(hash(sound)).second);rubCount+=sound.size();
  assert(witness.rub&&witness.contact);Panel p;p.capture(witness);std::array<uint16_t,width> row{};assert(p.row(5,row.data()));assert(row[(2*scene+1)*width/12]==0x07ff);
  wav(dir+"/Rub-"+materials[scene].name+".wav",sound);ppm(dir+"/Rub-"+materials[scene].name+".ppm",witness);
  a.touch(true,true,100,110);for(int i=0;i<rate/8;++i)a.sample();assert(!a.snapshot().contact);a.touch(true,true,110,120);assert(!a.snapshot().contact);
  a.touch(true,false,0,0);a.touch(true,true,110,120);assert(a.snapshot().contact);a.touch(false,true,110,120);assert(!a.snapshot().contact);a.touch(true,true,110,120);assert(!a.snapshot().contact);
  a.panic();for(int i=0;i<rate;++i)assert(a.sample()==0);a.touch(true,false,0,0);a.touch(true,true,int((2*scene+1)*width/12),10);assert(!a.snapshot().rub&&!a.snapshot().contact);
  std::cout<<"Rub-"<<materials[scene].name<<" peak="<<peak<<" stationary_energy="<<stationary<<" sustained_energy="<<energy<<" tail_energy="<<tail<<" spatial_diff="<<spatial<<'\n';
 }
 std::cout<<"PASS rub_scenes="<<rubSignatures.size()<<" rub_pcm_exact="<<rubCount<<'\n';
}
