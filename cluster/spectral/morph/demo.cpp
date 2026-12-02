#include "morph.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
using namespace morph;
Request gesture(unsigned seq){Request q{};head(q.data(),1,123,seq,20);for(unsigned i=0;i<4;++i){q[16+i]=uint8_t(seq*(i+3));q[20+4*i]=uint8_t(4+i*3+seq/40);q[21+4*i]=uint8_t(1+i);q[22+4*i]=uint8_t((seq%40)*64/39);q[23+4*i]=uint8_t(240-i*30);}return q;}
Reply full(const Request& q){Job j;assert(j.start(q));for(unsigned i=0;i<23;++i)assert(!j.step());assert(j.step());return j.result;}
int main(int argc,char** argv){
    if(argc==2&&std::strcmp(argv[1],"--pipe")==0){
#ifdef _WIN32
        if(_setmode(_fileno(stdin),_O_BINARY)==-1||_setmode(_fileno(stdout),_O_BINARY)==-1)return 5;
#endif
        Request q{};while(true){const auto n=std::fread(q.data(),1,q.size(),stdin);if(!n&&std::feof(stdin))return 0;if(n!=q.size())return 2;Reply r{};if(valid(q))r=full(q);if(std::fwrite(r.data(),1,r.size(),stdout)!=r.size()||std::fflush(stdout))return 3;}}
    if(argc!=2)return 2;
    // Independent analytic unmodulated single-bin and silence checks.
    auto pure=gesture(1);for(unsigned i=0;i<4;++i){pure[22+4*i]=0;pure[23+4*i]=0;}auto silence=full(pure);for(unsigned i=0;i<B;++i)assert(u16(silence.data()+H+2*i)==0);
    pure[23]=255;for(unsigned k=1;k<=63;++k){pure[20]=uint8_t(k);auto r=full(pure);for(unsigned j=1;j<=B;++j){const auto a=u16(r.data()+H+2*(j-1));assert(j==k?(a>=4090&&a<=4098):a<=2);}}
    Scheduler s(123);Reply r{};unsigned local=0,remote=0;std::ofstream out(argv[1],std::ios::binary);assert(out);
    for(unsigned seq=1;seq<=120;++seq){const auto q=gesture(seq);auto expected=full(q);const uint32_t t=0xfffffff0u+seq*13u;assert(s.begin(q,t,true));assert(!s.begin(q,t,true));auto wrong=expected;put32(wrong.data()+8,seq+1);assert(!s.accept(wrong,t+1));wrong=expected;put32(wrong.data()+4,124);assert(!s.accept(wrong,t+1));wrong=expected;put16(wrong.data()+H,65535);assert(!s.accept(wrong,t+1));if(seq%7){assert(s.accept(expected,t+1000));assert(!s.accept(expected,t+1001));++remote;}else{assert(!s.accept(expected,t+Scheduler::lease));for(unsigned k=0;k<24;++k)s.step(t+Scheduler::lease+k*100);++local;}assert(s.take(r,t+9000)&&r==expected);assert(!s.begin(q,t));out.write(reinterpret_cast<const char*>(r.data()),r.size());}
    auto q=gesture(121);assert(s.begin(q,0,true));assert(s.step(25000)==State::expired);assert(!s.take(r,25000));assert(s.clear_expired());q=gesture(122);assert(s.begin(q,0,true));assert(s.accept(full(q),1));assert(!s.take(r,25000));
    uint64_t digest=0;const auto start=std::chrono::steady_clock::now();for(unsigned i=1;i<=2000;++i){auto req=gesture(i%120+1);auto b=full(req);for(unsigned k=0;k<B;++k)digest+=u16(b.data()+H+2*k);}const auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
    std::printf("PASS analytic bins, scheduler local=%u remote=%u, stale/duplicate/epoch/range/deadline/wrap; 2000 frames %lld us digest=%llu; Job=%zu Scheduler=%zu request=%zu reply=%zu LUT=%zu\n",local,remote,static_cast<long long>(us),static_cast<unsigned long long>(digest),sizeof(Job),sizeof(Scheduler),sizeof(Request),sizeof(Reply),sizeof(quarter));return out?0:4;
}
