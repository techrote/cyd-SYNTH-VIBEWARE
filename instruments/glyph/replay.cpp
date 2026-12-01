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
 std::ofstream o(p,std::ios::binary);require(bool(o),"WAV open");o.write("RIFF",4);le32(o,uint32_t(36+pcm.size()*2));o.write("WAVEfmt ",8);le32(o,16);le16(o,1);le16(o,1);le32(o,glyph::rate);le32(o,glyph::rate*2);le16(o,2);le16(o,16);o.write("data",4);le32(o,uint32_t(pcm.size()*2));for(auto x:pcm)le16(o,uint16_t(x));require(bool(o),"WAV write");
}
uint64_t frame(const glyph::Snapshot& s,const std::filesystem::path& p={}){
 glyph::Panel panel;panel.capture(s);std::array<uint16_t,320> row{};std::ofstream o;
 if(!p.empty()){o.open(p,std::ios::binary);require(bool(o),"PPM open");o<<"P6\n320 240\n255\n";}
 uint64_t hash=1469598103934665603ull;
 for(int y=0;y<240;++y){require(panel.row(y,row.data()),"panel row");for(auto c:row){hash^=c;hash*=1099511628211ull;if(o){o.put(char(((c>>11)&31)*255/31));o.put(char(((c>>5)&63)*255/63));o.put(char((c&31)*255/31));}}}
 return hash;
}
void intervention(glyph::Engine& e,unsigned block){
 if(block==0)e.touch(true,false,0,0);
 if(block<150)e.touch(true,true,160+int(glyph::wave[(block*2)%256])*100/32768,120+int(glyph::wave[(block*2+64)%256])*70/32768);
 if(block==150)e.touch(true,false,0,0);
 if(block==220){e.touch(true,true,120,230);e.touch(true,false,0,0);}
 if(block>=225&&block<270)e.touch(true,true,100+int(block%19)*4,65+int(block%13)*6);
 if(block==270)e.touch(true,false,0,0);
 if(block==330){e.touch(true,true,200,230);e.touch(true,false,0,0);}
 if(block==335)e.touch(true,true,160,120);
 if(block==336)e.touch(true,false,0,0);
}
uint64_t geometry(const glyph::Snapshot& s){
 uint64_t h=1469598103934665603ull;
 for(const auto& path:s.strokes){h=(h^path.count)*1099511628211ull;h=(h^path.closed)*1099511628211ull;for(unsigned i=0;i<path.count;++i){h=(h^uint16_t(path.points[i].x))*1099511628211ull;h=(h^uint16_t(path.points[i].y))*1099511628211ull;}}
 return h;
}
void renderContinuity(){
 const std::array<std::array<glyph::Point,2>,7> lines{{
  {{{40,70},{280,70}}},{{{40,80},{280,105}}},{{{40,160},{280,135}}},
  {{{100,35},{120,205}}},{{{260,200},{245,35}}},{{{160,40},{160,200}}},{{{60,60},{60,60}}}
 }};
 glyph::Snapshot blank;blank.running=true;blank.selected=255;
 glyph::Panel background;background.capture(blank);
 std::vector<uint16_t> base(320*240),whole(320*240),strips(320*240),reversed(320*240);
 for(int y=0;y<240;++y)require(background.row(y,base.data()+y*320),"background row");
 for(const auto& endpoints:lines){
  auto state=blank;state.strokes[0].count=2;state.strokes[0].points[0]=endpoints[0];state.strokes[0].points[1]=endpoints[1];
  glyph::Panel panel;panel.capture(state);
  for(int y=0;y<240;++y)require(panel.row(y,whole.data()+y*320),"continuous full rows");
  // Compare a full image with the target's four-row strips and a seven-row partition.
  for(int group:{4,7}){
   std::array<uint16_t,320*7+2> tile{};
   for(int start=0;start<240;start+=group){
    const int count=std::min(group,240-start);tile.front()=tile[count*320+1]=0xbeef;
    for(int j=count-1;j>=0;--j)require(panel.row(start+j,tile.data()+1+j*320),"reverse strip row order");
    require(tile.front()==0xbeef&&tile[count*320+1]==0xbeef,"strip guard");
    std::copy_n(tile.data()+1,count*320,strips.data()+start*320);
   }
   require(strips==whole,"strip partition equals complete raster");
  }
  std::swap(state.strokes[0].points[0],state.strokes[0].points[1]);panel.capture(state);
  for(int y=0;y<240;++y)require(panel.row(y,reversed.data()+y*320),"reversed geometric line");
  // Independent integer line walk: every centreline pixel must be painted.
  int x=endpoints[0].x,y=endpoints[0].y;const int ex=endpoints[1].x,ey=endpoints[1].y;
  const int dx=std::abs(ex-x),dy=-std::abs(ey-y),sx=x<ex?1:-1,sy=y<ey?1:-1;int error=dx+dy;
  for(;;){
   require(whole[y*320+x]!=base[y*320+x],"centreline gap in horizontal/shallow/steep segment");
   if(x==ex&&y==ey)break;
   const int twice=2*error;if(twice>=dy){error+=dy;x+=sx;}if(twice<=dx){error+=dx;y+=sy;}
  }
  require(reversed==whole,"segment reversal preserves coverage");
 }
}
void gesture(glyph::Engine& e,int x,int y){e.touch(true,false,0,0);e.touch(true,true,x,y);e.touch(true,false,0,0);}
}
int main(int argc,char** argv){try{
 std::filesystem::path output;if(argc==3&&std::string(argv[1])=="--media"){output=argv[2];std::filesystem::create_directories(output);}else require(argc==1,"usage: replay [--media directory]");
 renderContinuity();
 std::array<int16_t,200> pcm{},split{};uint64_t combined=0;
 {
  glyph::Engine safety;
  safety.touch(true,true,100,100);safety.render(pcm.data(),pcm.size());
  safety.touch(true,true,290,230);safety.render(pcm.data(),pcm.size());
  for(auto sample:pcm)require(sample==0,"held drag into panic is silent");
  safety.touch(true,true,120,120);safety.render(pcm.data(),pcm.size());
  for(auto sample:pcm)require(sample==0,"held drag cannot restart panic");
  require(!safety.snapshot().running&&!safety.snapshot().contact,"dragged panic clears contact");
 }

 for(unsigned scene=0;scene<glyph::scenes.size();++scene){
  glyph::Engine a,b;a.reset(scene,1234);b.reset(scene,1234);std::vector<int16_t> media;media.reserve(144000);
  int min=32767,max=-32768;int64_t sum=0;long double square=0;unsigned clipped=0,nonzero=0;
  const auto initialHash=frame(a.snapshot());
  for(unsigned n=0;n<720;++n){
   intervention(a,n);intervention(b,n);a.render(pcm.data(),pcm.size());
   size_t offset=0;while(offset<split.size()){const size_t count=std::min(split.size()-offset,size_t(1+(n+offset*7)%79));b.render(split.data()+offset,count);offset+=count;}
   require(pcm==split,"sample partition invariance");require(a.invariant()&&b.invariant(),"geometry invariant");
   for(auto s:pcm){min=std::min(min,int(s));max=std::max(max,int(s));sum+=s;square+=int64_t(s)*s;clipped+=std::abs(int(s))>=26000;nonzero+=s!=0;media.push_back(s);}
  }
  require(geometry(a.snapshot())==geometry(b.snapshot()),"partition geometry invariance");
  const auto hash=frame(a.snapshot(),output.empty()?std::filesystem::path{}:output/(std::string(glyph::scenes[scene].name)+".ppm"));
  require(hash!=initialHash,"score evolves");require(nonzero>50000,"scene must produce meaningful PCM");require(clipped==0,"gain headroom");
  require(std::abs(double(sum)/media.size())<160,"DC mean bound");
  if(!output.empty())wav(output/(std::string(glyph::scenes[scene].name)+".wav"),media);
  combined^=hash;
  std::cout<<"scene="<<scene<<" pcm="<<media.size()<<" min="<<min<<" max="<<max<<" mean="<<double(sum)/media.size()<<" rms="<<std::sqrt(double(square/media.size()))<<" frame="<<hash<<" ticks="<<a.snapshot().ticks<<'\n';
  a.panic();for(unsigned n=0;n<20;++n){a.touch(true,true,100,100);a.render(pcm.data(),pcm.size());for(auto s:pcm)require(s==0,"held panic restart forbidden");}
  a.touch(true,false,0,0);a.touch(true,true,100,100);a.render(pcm.data(),pcm.size());require(a.snapshot().running,"release rearms");
  a.touch(false,true,100,100);a.render(pcm.data(),pcm.size());for(auto s:pcm)require(s==0,"invalid contact panic");
  a.touch(true,false,0,0);a.touch(true,true,100,100);for(unsigned n=0;n<16;++n)a.render(pcm.data(),pcm.size());require(!a.snapshot().running&&!a.snapshot().contact,"sample-clock touch lease");
 }
 glyph::Engine crossing;
 crossing.touch(true,true,100,100);crossing.touch(true,true,200,100);crossing.touch(true,false,0,0);
 crossing.touch(true,true,100,100);crossing.touch(true,true,100,200);crossing.touch(true,false,0,0);
 crossing.render(pcm.data(),96);
 require(crossing.snapshot().encounters[0].age>0,"drawn cursor intersection triggers encounter");
 glyph::Engine drawing;
 drawing.touch(true,true,50,50);drawing.touch(true,true,70,50);drawing.touch(true,true,70,70);drawing.touch(true,true,50,70);drawing.touch(true,true,50,50);drawing.touch(true,false,0,0);
 require(drawing.snapshot().strokes[0].closed,"closed path circulation");
 gesture(drawing,100,100);require(drawing.snapshot().strokes[1].count==8&&drawing.snapshot().strokes[1].closed,"tap creates a closed cell");
 const auto before=geometry(drawing.snapshot());gesture(drawing,120,230);
 drawing.touch(true,true,50,50);drawing.touch(true,true,90,90);drawing.touch(true,false,0,0);
 require(before!=geometry(drawing.snapshot()),"warp changes executable geometry");
 gesture(drawing,200,230);
 for(unsigned n=0;n<4;++n){
  const auto s=drawing.snapshot();
  for(const auto& path:s.strokes)if(path.count){gesture(drawing,path.points[0].x,path.points[0].y);break;}
 }
 for(const auto& path:drawing.snapshot().strokes)require(!path.count,"erase removes all paths");
 for(unsigned n=0;n<120;++n){drawing.render(pcm.data(),pcm.size());if(n>10)for(auto s:pcm)require(s==0,"erased voices reach exact silence");}
 gesture(drawing,40,230);
 for(unsigned n=0;n<2000;++n)drawing.touch(true,true,20+int(n*13%280),30+int(n*7%180));
 drawing.touch(true,false,0,0);require(drawing.invariant(),"fixed-capacity decimation");
 glyph::Engine a,b;uint32_t rng=7;std::array<uint16_t,322> row{};glyph::Panel panel;
 for(unsigned n=0;n<14400;++n){
  if(n%96==0){const auto scene=(n/96)%6;a.select(scene);b.select(scene);a.touch(true,false,0,0);b.touch(true,false,0,0);}
  rng=rng*1664525u+1013904223u;const int x=int(rng%512)-96,y=int((rng>>16)%360)-50;
  a.touch(true,true,x,y);b.touch(true,true,x,y);a.render(pcm.data(),pcm.size());b.render(split.data(),split.size());require(pcm==split,"stress replay");require(a.invariant(),"120 s geometry invariant");
  if(n%100==0){const auto before=geometry(a.snapshot());panel.capture(a.snapshot());row.front()=row.back()=0xbeef;for(int y=0;y<240;++y)require(panel.row(y,row.data()+1),"render stress");require(row.front()==0xbeef&&row.back()==0xbeef,"strip bounds");require(geometry(a.snapshot())==before,"render is read-only");}
 }
 a.touch(true,false,0,0);a.touch(true,true,std::numeric_limits<int>::min(),std::numeric_limits<int>::max());a.render(pcm.data(),200);for(auto s:pcm)require(s==0,"extreme touch panic");
 require(!panel.row(-1,row.data())&&!panel.row(240,row.data())&&!panel.row(0,nullptr),"invalid strips rejected");
 std::cout<<"PASS GLYPH six scenes, draw/warp/erase/capacity, partition replay, panic, malformed touch, lease, 120 s stress; core_bytes="<<sizeof(a)<<" snapshot_bytes="<<sizeof(glyph::Snapshot)<<" media_hash="<<combined<<'\n';
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
