#include "performance.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>
using namespace morph;
using namespace morph::performance;
static void sound(Panel& p){
    assert(p.touch({128,200,100,256}));
    for(unsigned i=0;i<=24;++i)p.tick(i,[](const Request&){return false;});
    assert(p.sounding());
}
int main(){
    Panel a(123),b(123);sound(a);sound(b);
    std::array<int16_t,512> aa{},bb{};
    a.render(aa.data(),aa.size());b.render(bb.data(),bb.size());assert(aa==bb);
    a.release();a.render(aa.data(),aa.size());
    for(unsigned i=0;i<16;++i){b.release();b.release();b.render(bb.data()+32*i,32);}
    int peak_a=0,peak_b=0,tail_b=0;
    for(unsigned i=128;i<512;++i){peak_a=std::max(peak_a,std::abs(int(aa[i])));peak_b=std::max(peak_b,std::abs(int(bb[i])));if(i>=480)tail_b=std::max(tail_b,std::abs(int(bb[i])));}
    std::printf("single-edge peak after 128=%d; polled peak=%d; polled final 32 peak=%d; exact=%d\n",peak_a,peak_b,tail_b,int(aa==bb));
    if(peak_a||peak_b||aa!=bb)return 1;
    // A new press followed by release must still cancel the new gesture.
    assert(b.touch({100,200,90,256}));b.tick(100,[](const Request&){return false;});
    b.release();b.release();for(unsigned i=0;i<24;++i)b.tick(101+i,[](const Request&){return false;});
    assert(!b.sounding());b.render(bb.data(),bb.size());for(auto s:bb)assert(s==0);
    assert(b.touch({100,200,90,256}));for(unsigned i=0;i<=24;++i)b.tick(200+i,[](const Request&){return false;});
    assert(b.sounding());b.render(bb.data(),bb.size());assert(std::any_of(bb.begin(),bb.end(),[](auto s){return s!=0;}));
    b.release();b.release();b.render(bb.data(),bb.size());for(unsigned i=128;i<512;++i)assert(bb[i]==0);
    std::puts("PASS repeated release, repress/cancel, fresh press, second fade");
}
