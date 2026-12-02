#pragma once
// Original portable spectral consumer. All calls must share one owner (audio task).
// Transfer admitted replies via the Platform-approved snapshot mechanism, not a shared mutable Voice.
#include "../morph.hpp"
namespace morph::voice {
struct Voice {
    static constexpr unsigned rate=24000, ramp=128, peak_budget=24000;
    // With 64 partials, 180 Hz keeps all fundamentals below Nyquist.
    bool pitch(unsigned hz) {
        if(hz<45||hz>180)return false;
        increment=uint32_t((uint64_t(hz)<<32)/rate);return true;
    }
    bool spectrum(const Reply& r,unsigned level=256) {
        if(level>256||!header(r.data(),2,2*B))return false;
        unsigned sum=0;
        for(unsigned k=0;k<B;++k){const auto v=u16(r.data()+H+2*k);if(v>32767)return false;sum+=v;}
        const unsigned denom=sum>peak_budget?sum:peak_budget;
        for(unsigned k=0;k<B;++k){
            const auto v=u16(r.data()+H+2*k);
            // Q8 amplitudes; conservative total headroom, quiet spectra remain quiet.
            target[k]=int32_t(uint64_t(v)*peak_budget*level/denom);
        }
        retarget();return true;
    }
    void mute(){target.fill(0);retarget();}
    int16_t sample(){
        int32_t sum=0;uint32_t p=phase;
        for(unsigned k=0;k<B;++k){
            const int32_t a=gain[k]/256;
            if(a){const unsigned i=p>>24,f=(p>>16)&255u;const auto s=sinq(i),t=sinq(i+1);sum+=a*(s+(t-s)*int32_t(f)/256);}
            p+=phase;
        }
        phase+=increment;
        if(left){--left;for(unsigned k=0;k<B;++k)gain[k]=left?gain[k]+delta[k]:target[k];}
        const auto x=sum/16384;
        return int16_t(x>32767?32767:x<-32768?-32768:x);
    }
    void render(int16_t* out,std::size_t count){for(std::size_t i=0;i<count;++i)out[i]=sample();}
    bool settled() const{return left==0;}
private:
    std::array<int32_t,B> gain{},target{},delta{};
    uint32_t phase=0,increment=uint32_t((uint64_t(94)<<32)/rate);
    unsigned left=0;
    void retarget(){left=ramp;for(unsigned k=0;k<B;++k)delta[k]=(target[k]-gain[k])/int32_t(ramp);}
};
} // namespace morph::voice
