#include "board.hpp"
#include <cassert>
#include <iostream>
using namespace membrane;
static void workload(bool rub){
 Board a,b;Panel expected;std::array<int16_t,128> pcm{},other{};std::array<uint16_t,width+2> row{},ref{};
 if(rub){for(auto* q:{&a,&b}){q->poll(true,false,0,0,0);q->poll(true,true,26,10,0);assert(q->snapshot().rub);q->poll(true,false,0,0,0);}}
 unsigned count=0,nonzero=0,frames=0,done=0,pixels=0,labels=7;int scan=height;
 for(unsigned i=0;i<4000;++i){const uint64_t now=1000ull*i;
  if(i%12==0){const bool down=i%360!=0;const int x=20+int(i%280),y=30+int(i%180);a.poll(true,down,x,y,now);b.poll(true,down,x,y,now);}
  bool due=a.digital(now,pcm.data());assert(due==b.digital(now,other.data()));if(due){assert(pcm==other);count+=pcm.size();for(auto v:pcm)nonzero+=v!=0;}
  unsigned ops=0;
  assert(a.present(now,[&]{++ops;assert(scan==height&&labels==7&&frames==done);expected.capture(b.snapshot());scan=0;labels=0;++frames;},[&](const Panel& p,int y,int n){++ops;assert(y==scan&&n==4&&labels==0);for(int j=0;j<n;++j){row.front()=row.back()=0xbeef;assert(p.row(y+j,row.data()+1)&&expected.row(y+j,ref.data()+1));assert(row.front()==0xbeef&&row.back()==0xbeef);for(int x=1;x<=width;++x){assert(row[x]==ref[x]);++pixels;}}scan+=n;return true;},[&](unsigned n){++ops;assert(scan==height&&n==labels);if(++labels==7)++done;}));assert(ops<=1);
 }
 assert(done>=40&&count==96000&&nonzero>1000);
 Board f;f.poll(true,false,0,0,0);if(rub){f.poll(true,true,26,10,0);f.poll(true,false,0,0,0);assert(f.snapshot().rub);}f.poll(true,true,100,100,1000);assert(f.digital(1000,pcm.data()));assert(f.snapshot().contact);
 assert(f.digital(80000,pcm.data()));assert(!f.snapshot().contact);for(auto v:pcm)assert(v==0);
 f.poll(true,true,200,100,81000);assert(!f.snapshot().contact);f.poll(true,false,0,0,82000);f.poll(true,true,200,100,83000);assert(f.snapshot().contact);
 f.poll(false,true,200,100,84000);assert(!f.snapshot().contact);assert(f.digital(90000,pcm.data()));for(auto v:pcm)assert(v==0);
 f.poll(true,false,0,0,91000);f.poll(true,true,100,100,92000);assert(f.digital(92000,pcm.data()));assert(f.digital(1000,pcm.data()));for(auto v:pcm)assert(v==0);
 Board broken;assert(broken.present(66667,[]{},[](const Panel&,int,int){assert(false);return true;},[](unsigned){assert(false);}));assert(!broken.present(66668,[]{assert(false);},[](const Panel&,int,int){return false;},[](unsigned){assert(false);}));
 std::cout<<"board PASS rub="<<rub<<" frames="<<done<<" pixels="<<pixels<<" pcm="<<count<<" nonzero="<<nonzero<<" board_bytes="<<sizeof(Board)<<'\n';
}
int main(){workload(false);workload(true);}
