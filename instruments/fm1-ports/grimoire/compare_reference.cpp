// Private, read-only reference comparison. No reference implementation is bundled.
#include "core.hpp"
extern "C" {
#include "orbit.h"
}
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <set>
#include <algorithm>
#include <cstdlib>

static_assert(grimoire::rate==ORBIT_RATE);
constexpr int block=128, hold=4096;
struct Result {
    std::uint32_t step=0;
    std::uint64_t energy=0, hash=14695981039346656037ull;
    int peak=0, release=0;
    std::array<std::int16_t,hold> pcm{};
};
static void stats(Result& r) {
    for(auto s:r.pcm) {
        r.peak=std::max(r.peak,std::abs(int(s)));
        r.energy+=std::uint64_t(std::int64_t(s)*s);
        auto bits=std::uint16_t(s);
        for(int b=0;b<2;++b) {r.hash^=(bits>>(8*b))&255u;r.hash*=1099511628211ull;}
    }
    assert(r.peak>0&&r.peak<=28000);
}
static Result cyd(int p,int x,int y) {
    grimoire::Engine e; e.material(p); e.down({x,y});
    Result r;
    for(int i=0;i<hold;i+=block) { e.move({x,y});e.process(r.pcm.data()+i,block); }
    auto a=e.snapshot(); assert(a.manual&&a.envelope==4096);
    e.sample();r.step=e.snapshot().phase[0]-a.phase[0];
    e.up();while(e.snapshot().envelope&&r.release<hold){e.sample();++r.release;}
    assert(!e.snapshot().envelope&&r.release>0&&r.release<hold);
    e.down({x,y}); for(int i=0;i<block;++i)e.sample();e.panic();
    for(int i=0;i<block;++i)assert(e.sample()==0);
    stats(r);return r;
}
static Result fm(int p,int x,int y) {
    Orbit e{};orbit_reset(&e,unsigned(p));orbit_xy(&e,unsigned(x),unsigned(y));orbit_gate(&e,1);
    Result r;orbit_render(&e,r.pcm.data(),hold);assert(e.gate&&e.env==32767);
    auto before=e.phase[0];std::int16_t sample=0;orbit_render(&e,&sample,1);r.step=e.phase[0]-before;
    orbit_gate(&e,0);while(e.env&&r.release<hold){orbit_render(&e,&sample,1);++r.release;}
    assert(!e.env&&r.release>0&&r.release<hold);
    orbit_gate(&e,1);for(int i=0;i<block;++i)orbit_render(&e,&sample,1);orbit_panic(&e);
    for(int i=0;i<block;++i){orbit_render(&e,&sample,1);assert(sample==0);}
    stats(r);return r;
}
int main(){
    std::cout<<"material,x,y,cyd_step,fm_step,cyd_peak,fm_peak,cyd_energy,fm_energy,cyd_release,fm_release,cyd_hash,fm_hash\n";
    for(int p=0;p<3;++p){
        std::set<std::uint32_t> cyd_notes,fm_notes;
        std::uint32_t last_c=0,last_f=0;
        for(int x=0;x<128;++x){
            const auto c0=cyd(p,x,0),c1=cyd(p,x,127),f0=fm(p,x,0),f1=fm(p,x,127);
            assert(c0.step==c1.step&&f0.step==f1.step);
            assert(c0.step>=last_c&&f0.step>=last_f);
            last_c=c0.step;last_f=f0.step;cyd_notes.insert(last_c);fm_notes.insert(last_f);
            assert(c0.pcm!=c1.pcm&&f0.pcm!=f1.pcm);
            for(int y:{0,127}){
                const auto& c=y?c1:c0;const auto& f=y?f1:f0;
                std::cout<<p<<','<<x<<','<<y<<','<<c.step<<','<<f.step<<','<<c.peak<<','<<f.peak<<','<<c.energy<<','<<f.energy<<','<<c.release<<','<<f.release<<','<<c.hash<<','<<f.hash<<'\n';
            }
        }
        assert(cyd_notes.size()==24&&fm_notes.size()==24);
    }
}
