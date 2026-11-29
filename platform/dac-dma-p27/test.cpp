#include "dma_session.hpp"
#include "core.hpp"
#include <cassert>
#include <iostream>
using cyd_dma::Session;
struct Fixture {
    Session session;
    std::array<std::array<std::uint8_t,256>,4> dma{};
    bool partial=false;
    unsigned writes=0,nonneutral=0;
    void eof(unsigned i){session.eof(dma[i].data(),256,256,[&](void* p,std::size_t n,const std::uint8_t* v,std::size_t k){
        assert(p==dma[i].data()&&n==256&&k==128);++writes;
        if(partial)return false;
        for(unsigned j=0;j<k;++j){dma[i][2*j]=0;dma[i][2*j+1]=v[j];nonneutral+=v[j]!=128;}return true;});}
    void prime(){for(unsigned i=0;i<7;++i){eof(i%4);assert(!session.primed());}eof(3);assert(session.primed());}
    void neutral(unsigned i){for(unsigned j=0;j<128;++j)assert(dma[i][2*j+1]==128);}
};
int main(){
    std::array<std::int16_t,128> pcm{},expected{};
    Fixture f;assert(!f.session.arm(true));f.prime();assert(f.nonneutral==0);
    grimoire::Engine engine,ref;engine.start_orbit();ref.start_orbit();
    for(unsigned i=0;i<2;++i){engine.process(pcm.data(),128);assert(f.session.push(pcm.data()));}
    assert(!f.session.arm(false));assert(f.session.arm(true));
    for(unsigned i=0;i<4096;++i){
        auto k=i%4;f.eof(k);ref.process(expected.data(),128);
        for(unsigned j=0;j<128;++j)assert(f.dma[k][2*j+1]==Session::encode(expected[j]));
        engine.process(pcm.data(),128);assert(f.session.push(pcm.data()));
    }
    assert(f.nonneutral>100000);f.session.panic();assert(!f.session.push(pcm.data()));
    for(unsigned i=0;i<8;++i){f.eof(i%4);f.neutral(i%4);}assert(!f.session.arm(true));
    Fixture under;under.prime();assert(under.session.push(pcm.data()));assert(under.session.push(pcm.data()));assert(under.session.arm(true));under.eof(0);under.eof(1);under.eof(2);assert(under.session.failed());under.neutral(2);assert(!under.session.arm(true));
    Fixture full;full.prime();for(int i=0;i<4;++i)assert(full.session.push(pcm.data()));assert(!full.session.push(pcm.data()));assert(full.session.queued()==4);
    Fixture short_write;short_write.partial=true;short_write.eof(0);assert(short_write.session.failed());
    Fixture malformed;malformed.session.eof(nullptr,256,256,[](auto...){assert(false);return true;});assert(malformed.session.failed());
    Fixture extra;extra.prime();int unknown=0;extra.session.eof(&unknown,256,256,[](auto...){assert(false);return true;});assert(extra.session.failed());
    Fixture wrong_size;wrong_size.session.eof(wrong_size.dma[0].data(),256,128,[](auto...){assert(false);return true;});assert(wrong_size.session.failed());
    std::cout<<"PASS 524288 actual Grimoire DAC codes, "<<f.nonneutral<<" nonneutral, 8 neutral prime callbacks, 8 post-panic neutral callbacks, underrun, full queue, short write, invalid address/size, one-shot inhibit; sizeof Session="<<sizeof(Session)<<'\n';
}
