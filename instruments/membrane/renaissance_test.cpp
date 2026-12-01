#include "board.hpp"
#include <cassert>
#include <climits>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>
using namespace membrane;
static void le(std::ostream& f,uint32_t v,int bytes){while(bytes--){f.put(char(v&255));v>>=8;}}
static void wav(const std::string& path,const std::vector<int16_t>& a){
 std::ofstream f(path,std::ios::binary);f.write("RIFF",4);le(f,36+2*a.size(),4);f.write("WAVEfmt ",8);le(f,16,4);le(f,1,2);le(f,1,2);le(f,rate,4);le(f,2*rate,4);le(f,2,2);le(f,16,2);f.write("data",4);le(f,2*a.size(),4);for(auto v:a)le(f,uint16_t(v),2);assert(f.good());
}
static void ppm(const std::string& path,const Snapshot& s){
 Panel p;p.capture(s);std::array<uint16_t,width+2> row{};std::ofstream f(path,std::ios::binary);f<<"P6\n320 240\n255\n";
 for(int y=0;y<height;++y){row.front()=row.back()=0xbeef;assert(p.row(y,row.data()+1));assert(row.front()==0xbeef&&row.back()==0xbeef);for(int x=1;x<=width;++x){auto c=row[x];f.put(char(((c>>11)&31)*255/31));f.put(char(((c>>5)&63)*255/63));f.put(char((c&31)*255/31));}}
 assert(f.good());
}
static uint64_t hash(const std::vector<int16_t>& a){uint64_t h=1469598103934665603ull;for(auto v:a)h=(h^uint16_t(v))*1099511628211ull;return h;}
static void release(Engine& e){e.touch(true,false,0,0);}
static void stretch(Engine& e,int x,int y){release(e);e.touch(true,true,5,120);e.touch(true,true,x,y);assert(e.snapshot().gesture==1);release(e);}
static void pin(Engine& e,int x,int y){release(e);e.touch(true,true,315,120);e.touch(true,true,x,y);assert(e.snapshot().gesture==2);release(e);}
static uint64_t ring(Engine& e,std::vector<int16_t>& out){
 release(e);e.touch(true,true,97,91);e.render(out.data(),out.size());uint64_t energy=0;
 for(auto v:out){assert(std::abs(int(v))<=23592);energy+=uint64_t(int64_t(v)*v);}
 return energy;
}
int main(int argc,char** argv){
 const std::string dir=argc>1?argv[1]:"renaissance-media";std::filesystem::create_directories(dir);
 uint64_t exact=0;std::set<uint64_t> signatures;
 for(unsigned scene=0;scene<materials.size();++scene){
  for(bool rub:{false,true}){
   Engine a,b;for(auto* e:{&a,&b}){e->select(scene);release(*e);if(rub){e->touch(true,true,int((2*scene+1)*width/12),10);release(*e);}}
   std::vector<int16_t> sound(rate*6),split(sound.size());Snapshot witness{};int peak=0;uint64_t squares=0;int64_t sum=0;
   for(unsigned at=0;at<sound.size();at+=120){
    const unsigned t=at/120;
    for(auto* e:{&a,&b}){
     if(t==0)release(*e);
     if(t<200)e->touch(true,true,55+int(t*11%240),65+int(t*3%130));
     if(t==200)release(*e);
     if(t==201)e->touch(true,true,5,120);
     if(t>=202&&t<300)e->touch(true,true,12+int((t-202)*3),219-int((t-202)*2));
     if(t==300)release(*e);
     if(t>300&&t<500)e->touch(true,true,65+int(t*7%220),45+int(t*5%160));
     if(t==500)pin(*e,93,83);
     if(t==501)pin(*e,205,155);
     if(t==502)pin(*e,146,116);
     if(t>502&&t<1000)e->touch(true,true,60+int(t*13%235),40+int(t*11%170));
     if(t==1000)release(*e);
    }
    a.render(sound.data()+at,120);b.render(split.data()+at,13);b.render(split.data()+at+13,1);b.render(split.data()+at+14,106);
    if(t==800)witness=a.snapshot();
    for(auto v:a.snapshot().displacement)assert(std::isfinite(v)&&std::fabs(v)<2.f);
   }
   assert(sound==split);exact+=sound.size();for(auto v:sound){peak=std::max(peak,std::abs(int(v)));squares+=uint64_t(int64_t(v)*v);sum+=v;}
   assert(peak>100&&peak<=23592&&squares>1000000&&std::abs(double(sum)/sound.size())<100);
   assert(witness.stretchX!=128&&witness.stretchY!=128);for(auto p:witness.pins)assert(p.active);
   assert(signatures.insert(hash(sound)).second);
   const std::string name=std::string(rub?"Prepared-Rub-":"Prepared-Strike-")+materials[scene].name;
   wav(dir+"/"+name+".wav",sound);ppm(dir+"/"+name+".ppm",witness);
   a.panic();for(int i=0;i<rate;++i)assert(a.sample()==0);
   a.touch(true,true,100,100);assert(!a.snapshot().contact);release(a);a.touch(true,true,100,100);assert(a.snapshot().contact);
   a.select(scene);assert(a.snapshot().stretchX==128&&a.snapshot().stretchY==128);for(auto p:a.snapshot().pins)assert(!p.active);
   std::cout<<name<<" peak="<<peak<<" dc="<<double(sum)/sound.size()<<" hash="<<hash(sound)<<'\n';
  }
  Engine plain,tension,damperA,damperB;for(auto* e:{&plain,&tension,&damperA,&damperB})e->select(scene);
  stretch(tension,270,42);pin(damperA,93,83);pin(damperB,205,155);
  std::vector<int16_t> p(rate),t(rate),da(rate),db(rate);
  const auto pe=ring(plain,p),te=ring(tension,t),ae=ring(damperA,da),be=ring(damperB,db);
  assert(pe>0&&te>0&&ae<pe&&be<pe&&p!=t&&da!=db);
  unsigned difference=0;for(unsigned i=0;i<p.size();++i)difference+=p[i]!=t[i];assert(difference>rate/2);
  std::cout<<materials[scene].name<<" plain_energy="<<pe<<" pin_a="<<ae<<" pin_b="<<be<<" stretch_diff="<<difference<<'\n';
 }
 Engine e;stretch(e,319,20);pin(e,14,21);pin(e,305,218);pin(e,160,120);pin(e,88,88);assert(e.snapshot().pins[0].x==88);
 for(const int x:{INT_MIN,-1,320,INT_MAX}){release(e);e.touch(true,true,5,100);e.touch(true,true,x,100);assert(!e.snapshot().contact);e.touch(true,true,100,100);assert(!e.snapshot().contact);}
 for(const int y:{INT_MIN,-1,240,INT_MAX}){release(e);e.touch(true,true,315,100);e.touch(true,true,100,y);assert(!e.snapshot().contact);}
 release(e);e.touch(true,true,5,100);for(int i=0;i<rate/8;++i)e.sample();assert(!e.snapshot().contact);e.touch(true,true,100,100);assert(!e.snapshot().contact);
 release(e);e.touch(true,true,315,100);e.touch(false,true,100,100);assert(!e.snapshot().contact);e.touch(true,true,100,100);assert(!e.snapshot().contact);
 // Bounded long-run alternation of extreme stretching, pin overwrite and rub.
 e.select(1);release(e);e.touch(true,true,80,10);release(e);
 for(unsigned i=0;i<rate*30;++i){
  if(i%1200==0){stretch(e,(i/1200)%2?319:0,(i/1200)%2?20:219);pin(e,12+int(i/1200*71%296),20+int(i/1200*29%200));}
  if(i%120==0)e.touch(true,true,16+int(i/120*37%285),25+int(i/120*11%190));
  assert(std::abs(int(e.sample()))<=23592);if(i%1200==0)for(auto v:e.snapshot().displacement)assert(std::isfinite(v)&&std::fabs(v)<2.f);
 }
 e.panic();for(int i=0;i<rate;++i)assert(e.sample()==0);
 Board board;std::array<int16_t,128> block{};board.poll(true,false,0,0,0);board.poll(true,true,5,100,1000);board.poll(true,true,280,40,2000);assert(board.snapshot().gesture==1);board.digital(2000,block.data());board.digital(80000,block.data());assert(!board.snapshot().contact);for(auto v:block)assert(v==0);
 std::cout<<"PASS prepared_scenes="<<signatures.size()<<" partition_samples="<<exact<<" stress_seconds=30 engine_bytes="<<sizeof(Engine)<<" panel_bytes="<<sizeof(Panel)<<" board_bytes="<<sizeof(Board)<<'\n';
}
