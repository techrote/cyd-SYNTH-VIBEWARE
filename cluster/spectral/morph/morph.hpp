#pragma once
// HYBRID086 original bounded procedural spectrum; single control-task owner.
#include <array>
#include <cstddef>
#include <cstdint>
namespace morph {
constexpr unsigned N=256, B=64, H=16;
using Request=std::array<uint8_t,36>;
using Reply=std::array<uint8_t,H+2*B>;
constexpr int16_t quarter[65]={0,402,804,1205,1606,2006,2404,2801,3196,3590,3981,4370,4756,5139,5520,5897,6270,6639,7005,7366,7723,8076,8423,8765,9102,9434,9759,10079,10394,10702,11003,11297,11585,11866,12140,12406,12665,12916,13160,13395,13623,13842,14053,14256,14449,14635,14811,14978,15137,15286,15426,15557,15679,15791,15893,15986,16069,16143,16207,16261,16305,16340,16364,16379,16384};
inline int32_t sinq(unsigned p){p&=255u;const unsigned i=p&63u;const int32_t a=quarter[(p&64u)?64-i:i];return (p&128u)?-a:a;}
inline uint16_t u16(const uint8_t* p){return uint16_t(unsigned(p[0])|(unsigned(p[1])<<8));}
inline uint32_t u32(const uint8_t* p){return uint32_t(u16(p))|(uint32_t(u16(p+2))<<16);}
inline void put16(uint8_t* p,uint16_t x){p[0]=uint8_t(x);p[1]=uint8_t(x>>8);}
inline void put32(uint8_t* p,uint32_t x){put16(p,uint16_t(x));put16(p+2,uint16_t(x>>16));}
inline void head(uint8_t* p,unsigned kind,uint32_t epoch,uint32_t seq,unsigned size){p[0]='S';p[1]='M';p[2]=1;p[3]=uint8_t(kind);put32(p+4,epoch);put32(p+8,seq);put16(p+12,uint16_t(size));put16(p+14,0);}
inline bool header(const uint8_t* p,unsigned kind,unsigned size){return p[0]=='S'&&p[1]=='M'&&p[2]==1&&p[3]==kind&&u32(p+4)&&u32(p+8)&&u16(p+12)==size&&!u16(p+14);}
inline bool valid(const Request& q){if(!header(q.data(),1,20))return false;for(unsigned i=0;i<4;++i){const auto* v=q.data()+20+4*i;if(v[0]<1||v[0]>63||v[1]<1||v[1]>32||v[2]>64)return false;}return true;}
inline uint64_t root(uint64_t x){uint64_t r=0,b=uint64_t{1}<<62;while(b>x)b>>=2;while(b){if(x>=r+b){x-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return r;}
struct Job {
    Request q{}; Reply result{}; std::array<int16_t,N> samples{}; unsigned cursor=0;
    bool start(const Request& in){if(!valid(in))return false;q=in;cursor=0;head(result.data(),2,u32(q.data()+4),u32(q.data()+8),2*B);return true;}
    // Exactly 8 generation slices of 32 samples, followed by 16 slices of 4 bins.
    bool step(){if(cursor>=24)return true;
        if(cursor<8){for(unsigned n=cursor*32;n<(cursor+1)*32;++n){int32_t sum=0;for(unsigned i=0;i<4;++i){const auto* v=q.data()+20+i*4;const unsigned phase=q[16+i];const int32_t shift=sinq(unsigned(v[1])*n+phase)*v[2]/16384;sum+=sinq(unsigned(v[0])*n+phase+unsigned(shift))*v[3];}samples[n]=int16_t(sum/1020);}}
        else{for(unsigned k=(cursor-8)*4+1;k<=(cursor-7)*4;++k){int64_t re=0,im=0;// sin/cos(k*(n+128)) equal (-1)^k times the first-half coefficient.
            // Pair samples before multiplication; |pair| <= 32768 for generated samples,
            // <= 65536 even for arbitrary int16_t input. Products fit int32_t.
            const int32_t sign=(k&1u)?-1:1;
            for(unsigned n=0;n<N/2;++n){const int32_t pair=int32_t(samples[n])+sign*int32_t(samples[n+N/2]);re+=pair*sinq(k*n+64);im+=pair*sinq(k*n);}re/=16384;im/=16384;const auto m=root(uint64_t(re*re+im*im))*2/N;put16(result.data()+H+2*(k-1),uint16_t(m>32767?32767:m));}}
        return ++cursor==24;
    }
};
enum class State {idle,waiting,local,ready,expired};
struct Scheduler {
    static constexpr uint32_t lease=5000, deadline=25000; // microseconds, not measured target budgets
    explicit Scheduler(uint32_t e):epoch(e){}
    State state=State::idle; Job job{}; Reply output{}; bool remote=false;
    const uint32_t epoch; uint32_t last=0, began=0;
    bool begin(const Request& q,uint32_t now,bool offload=false){if(state!=State::idle||!valid(q)||u32(q.data()+4)!=epoch||u32(q.data()+8)<=last)return false;if(!job.start(q))return false;last=u32(q.data()+8);began=now;remote=false;state=offload?State::waiting:State::local;return true;}
    bool accept(const Reply& r,uint32_t now){if(state!=State::waiting||uint32_t(now-began)>=lease||!header(r.data(),2,2*B)||u32(r.data()+4)!=epoch||u32(r.data()+8)!=last)return false;for(unsigned i=0;i<B;++i)if(u16(r.data()+H+2*i)>32767)return false;output=r;remote=true;state=State::ready;return true;}
    State step(uint32_t now){if(state!=State::waiting&&state!=State::local)return state;const uint32_t age=now-began;if(age>=deadline)return state=State::expired;if(state==State::waiting){if(age<lease)return state;state=State::local;}if(job.step()){output=job.result;state=State::ready;}return state;}
    // Consumer checks age again: no stale publication after a scheduling stall.
    bool take(Reply& r,uint32_t now){if(state!=State::ready)return false;state=State::idle;if(uint32_t(now-began)>=deadline)return false;r=output;return true;}
    bool clear_expired(){if(state!=State::expired)return false;state=State::idle;return true;}
};
static_assert(Request{}.size()<=250&&Reply{}.size()<=250,"mixed-version packet limit");
}
