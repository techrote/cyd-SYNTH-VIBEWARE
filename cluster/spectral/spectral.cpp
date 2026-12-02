// Original HYBRID085 experimental control-rate spectral kernel; C++17.
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
namespace spectral {
constexpr unsigned N=64, B=16, H=16;
using Samples=std::array<int16_t,N>;
using Bands=std::array<uint16_t,B>;
using Request=std::array<uint8_t,H+2*N>;
using Reply=std::array<uint8_t,H+2*B>;
constexpr int16_t sine[N]={0,1606,3196,4756,6270,7723,9102,10394,11585,12665,13623,14449,15137,15679,16069,16305,16384,16305,16069,15679,15137,14449,13623,12665,11585,10394,9102,7723,6270,4756,3196,1606,0,-1606,-3196,-4756,-6270,-7723,-9102,-10394,-11585,-12665,-13623,-14449,-15137,-15679,-16069,-16305,-16384,-16305,-16069,-15679,-15137,-14449,-13623,-12665,-11585,-10394,-9102,-7723,-6270,-4756,-3196,-1606};
uint64_t isqrt(uint64_t x) {
    uint64_t r=0, bit=uint64_t{1}<<62;
    while(bit>x) bit>>=2;
    while(bit){if(x>=r+bit){x-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}
    return r;
}
Bands analyze(const Samples& s) {
    Bands out{};
    for(unsigned k=1;k<=B;++k){
        int64_t re=0, im=0;
        for(unsigned n=0;n<N;++n){const unsigned p=(k*n)&63u;
            re+=int32_t(s[n])*sine[(p+16)&63u];
            im+=int32_t(s[n])*sine[p];}
        re/=16384; im/=16384;
        const uint64_t m=isqrt(uint64_t(re*re+im*im))*2/N;
        out[k-1]=uint16_t(m>32767?32767:m);
    }
    return out;
}
uint16_t u16(const uint8_t* p){return uint16_t(unsigned(p[0])|(unsigned(p[1])<<8));}
uint32_t u32(const uint8_t* p){return uint32_t(u16(p))|(uint32_t(u16(p+2))<<16);}
void put16(uint8_t* p,uint16_t x){p[0]=uint8_t(x);p[1]=uint8_t(x>>8);}
void put32(uint8_t* p,uint32_t x){put16(p,uint16_t(x));put16(p+2,uint16_t(x>>16));}
void header(uint8_t* p,uint8_t kind,uint32_t epoch,uint32_t seq,uint16_t size){
    p[0]='S';p[1]='P';p[2]=1;p[3]=kind;put32(p+4,epoch);put32(p+8,seq);put16(p+12,size);put16(p+14,0);
}
bool process(const Request& q, Reply& r){
    r={};
    if(q[0]!='S'||q[1]!='P'||q[2]!=1||q[3]!=1||!u32(q.data()+4)||!u32(q.data()+8)||u16(q.data()+12)!=2*N||u16(q.data()+14))return false;
    Samples s{};
    for(unsigned n=0;n<N;++n){const int32_t v=u16(q.data()+H+2*n);s[n]=int16_t(v>=32768?v-65536:v);}
    const auto b=analyze(s);
    header(r.data(),2,u32(q.data()+4),u32(q.data()+8),2*B);
    for(unsigned k=0;k<B;++k)put16(r.data()+H+2*k,b[k]);
    return true;
}
int selftest(){
    Samples s{};for(auto v:analyze(s))if(v)return 1;
    for(unsigned k=1;k<=B;++k){
        for(unsigned phase=0;phase<N;phase+=7){
            for(unsigned n=0;n<N;++n)s[n]=sine[(k*n+phase)&63u];
            const auto b=analyze(s);
            for(unsigned j=0;j<B;++j)if(j+1==k?(b[j]<16380||b[j]>16387):b[j]>3)return 2;
        }
    }
    s.fill(std::numeric_limits<int16_t>::min());for(auto v:analyze(s))if(v)return 3;
    Request q{};Reply r{};header(q.data(),1,123,456,2*N);
    for(unsigned n=0;n<N;++n)put16(q.data()+H+2*n,uint16_t(sine[n]));
    if(!process(q,r)||u32(r.data()+4)!=123||u32(r.data()+8)!=456||u16(r.data()+H)<16380)return 4;
    for(unsigned i: {0u,1u,2u,3u,12u,14u,15u}){auto bad=q;bad[i]^=0x80;if(process(bad,r))return 5;}
    for(unsigned i: {4u,8u}){auto bad=q;put32(bad.data()+i,0);if(process(bad,r))return 6;}
    uint32_t seed=1;uint64_t digest=0;
    const auto start=std::chrono::steady_clock::now();
    constexpr unsigned trials=10000;
    for(unsigned t=0;t<trials;++t){for(auto& v:s){seed=seed*1664525u+1013904223u;int32_t z=int32_t(seed>>16);v=int16_t(z>=32768?z-65536:z);}for(auto v:analyze(s))digest+=v;}
    const auto us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-start).count();
    std::printf("PASS spectral bins/phase/silence/DC/codec; %u frames in %lld us; digest=%llu; request=%zu reply=%zu samples=%zu bands=%zu LUT=%zu\n",trials,static_cast<long long>(us),static_cast<unsigned long long>(digest),sizeof(Request),sizeof(Reply),sizeof(Samples),sizeof(Bands),sizeof(sine));return 0;
}
}
int main(int argc,char** argv){
    using namespace spectral;
    if(argc==2&&std::strcmp(argv[1],"--selftest")==0)return selftest();
    if(argc!=2||std::strcmp(argv[1],"--pipe")!=0)return 2;
#ifdef _WIN32
    if(_setmode(_fileno(stdin),_O_BINARY)==-1||_setmode(_fileno(stdout),_O_BINARY)==-1)return 3;
#endif
    Request q{};Reply r{};
    for(;;){const auto n=std::fread(q.data(),1,q.size(),stdin);if(n==0&&std::feof(stdin))return 0;if(n!=q.size())return 4;
        process(q,r);if(std::fwrite(r.data(),1,r.size(),stdout)!=r.size()||std::fflush(stdout))return 5;}
}
