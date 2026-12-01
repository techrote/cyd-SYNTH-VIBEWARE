#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <limits>

namespace phase {
constexpr unsigned rate=24000, block=128, width=320, height=240, field=208;
constexpr float tau=6.2831853071795864769f;
static_assert(std::atomic<uint32_t>::is_always_lock_free,"32-bit atomics required");
struct Control {
    unsigned x=160,y=104,preset=0,seq=0,loop=0; // loop is UI-only; not serialized
    bool alt=false,quant=false,gate=false,panic=false;
    unsigned loopRate=1; // UI-only: slow, normal, fast
    bool loopReverse=false;
    unsigned topology=0; // 0 mutual, 1 independent, 2 A drives B, 3 phase-memory basin
    uint32_t pack() const {
        return std::min(x,319u)|(std::min(y,207u)<<9)|(std::min(preset,5u)<<17)|
            (uint32_t(alt)<<20)|(uint32_t(quant)<<21)|(uint32_t(gate)<<22)|
            (uint32_t(panic)<<23)|((seq&63u)<<24)|(std::min(topology,3u)<<30);
    }
    static Control decode(uint32_t w) {
        Control c;
        c.x=std::min(w&511u,319u); c.y=std::min((w>>9)&255u,207u);
        c.preset=std::min((w>>17)&7u,5u); c.alt=(w>>20)&1;
        c.quant=(w>>21)&1;c.gate=(w>>22)&1;c.panic=(w>>23)&1;c.seq=(w>>24)&63u;c.topology=w>>30;
        return c;
    }
};
class Surface {
    struct XY {uint16_t x,y;};
    std::array<XY,64> gesture_{};
    unsigned count_=0,index_=0;
    uint32_t lastTick_=0;
    bool down_=false,playing_=false,clockArmed_=false;
    bool adjusting_=false,adjustMoved_=false,reverseCycle_=false;
    int adjustX_=0,adjustY_=0;
    bool modifying_=false,modifyMoved_=false;
    int modifyX_=0,modifyY_=0;
    void append() {
        if(count_<gesture_.size())gesture_[count_++]={uint16_t(c.x),uint16_t(c.y)};
    }
    void clearLoop() {
        c.loop=0;count_=index_=0;clockArmed_=false;c.gate=false;
        adjusting_=adjustMoved_=reverseCycle_=false;c.loopRate=1;c.loopReverse=false;
    }
public:
    Control c{};
    // R arms one field gesture; release loops it with one silent control tick.
    // UI owner only. Fixed capacity, no unbounded catch-up or audio-thread work.
    void touch(bool down,int x,int y) {
        x=std::clamp(x,0,319); y=std::clamp(y,0,239);
        // Emergency control overrides an existing gesture; release is required to restart.
        if(down&&y>=int(field)&&x>=288) {
            if(!down_||!c.panic||playing_||adjusting_||modifying_||c.loop)cancel();
            down_=true;return;
        }
        if(down&&!down_) {
            playing_=y<int(field);
            if(playing_) {
                if(c.loop==3)clearLoop();
                c.panic=false;
                if(c.loop==1){c.loop=2;count_=index_=0;clockArmed_=false;}
            } else if(x<192)c.preset=unsigned(x/32);
            else if(x<224)c.quant=!c.quant;
            else if(x<256){modifying_=true;modifyMoved_=false;modifyX_=x;modifyY_=y;}
            else if(x<288){
                if(c.loop==3){adjusting_=true;adjustMoved_=false;adjustX_=x;adjustY_=y;}
                else if(c.loop)clearLoop();else{c.loop=1;c.gate=false;}
            } else {clearLoop();c.panic=true;}
        }
        if(modifying_) {
            if(down) {
                if(std::abs(x-modifyX_)>=12||std::abs(y-modifyY_)>=12)modifyMoved_=true;
                if(modifyMoved_)c.topology=y<32?3u:(x<107?1u:(x<214?2u:0u));
            } else {
                if(!modifyMoved_)c.alt=!c.alt;
                modifying_=false;
            }
        }
        if(adjusting_) {
            if(down) {
                if(std::abs(x-adjustX_)>=12||std::abs(y-adjustY_)>=12)adjustMoved_=true;
                if(adjustMoved_) {
                    c.loopRate=y<80?2u:(y<160?1u:0u);
                    if(x<120)c.loopReverse=true;else if(x>200)c.loopReverse=false;
                }
            } else {
                if(!adjustMoved_)clearLoop();
                adjusting_=false;
            }
        }
        if(down&&playing_) {
            c.x=unsigned(x);c.y=unsigned(std::min(y,207));
            if(c.loop==2&&count_==0)append();
        }
        if(!down&&playing_) {
            if(c.loop==2) {
                if(count_>=2){c.loop=3;index_=0;clockArmed_=false;c.gate=false;}
                else clearLoop();
            }
            playing_=false;
        }
        down_=down;
        if(c.loop!=3)c.gate=down&&playing_&&!c.panic;
        ++c.seq;
    }
    void tick(uint32_t now) {
        if(c.loop<2)return;
        if(!clockArmed_){lastTick_=now;clockArmed_=true;return;}
        const uint32_t elapsed=now-lastTick_;
        const uint32_t period=c.loop==3?(c.loopRate==0?64u:(c.loopRate==2?16u:32u)):32u;
        if(elapsed<period)return;
        lastTick_=elapsed>=2*period?now:lastTick_+period;
        if(c.loop==2){if(playing_)append();}
        else if(index_==count_){c.gate=false;index_=0;}
        else {
            if(index_==0)reverseCycle_=c.loopReverse;
            const auto p=gesture_[reverseCycle_?count_-1-index_:index_];++index_;
            c.x=p.x;c.y=p.y;c.gate=!c.panic;
        }
        ++c.seq;
    }
    void cancel() {down_=false;playing_=false;modifying_=false;clearLoop();c.panic=true;++c.seq;}
    void heartbeat() {++c.seq;}
};
struct Patch {const char* name;float ratio,couple,morph,detune,mix;uint16_t color;};
inline constexpr std::array<Patch,6> patches{{
    {"Glass",1.5f,0.12f,0.15f,0.002f,0.30f,0x67df},
    {"Metal",1.414214f,0.68f,0.43f,0.007f,0.65f,0xfd25},
    {"Soft",1.0f,0.04f,0.03f,0.003f,0.25f,0x8790},
    {"Detune",1.0f,0.24f,0.10f,0.034f,0.52f,0xc55f},
    {"Lock",2.0f,0.88f,0.35f,0.008f,0.45f,0xff08},
    {"Flux",1.618034f,0.92f,0.56f,0.018f,0.72f,0xf4b6}
}};
struct Point {uint16_t x=160,y=104;};
class Points {
    std::array<Point,256> data_{};
    std::atomic<uint32_t> w_{0},r_{0};
public:
    bool push(Point p) {
        auto w=w_.load(std::memory_order_relaxed);
        if(w-r_.load(std::memory_order_acquire)>=data_.size())return false;
        data_[w&255u]=p;w_.store(w+1,std::memory_order_release);return true;
    }
    bool pop(Point& p) {
        auto r=r_.load(std::memory_order_relaxed);
        if(r==w_.load(std::memory_order_acquire))return false;
        p=data_[r&255u];r_.store(r+1,std::memory_order_release);return true;
    }
};
// Preserve the M4 separate binary32 multiply/add rounding contract in every consumer.
#if defined(__FAST_MATH__)
#error PHASESPACE requires non-fast-math arithmetic
#endif
#if defined(_MSC_VER)
#pragma float_control(precise, on, push)
#pragma fp_contract(off)
#elif defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize ("fp-contract=off")
#endif
static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559,"binary32 required");
class Engine {
    std::array<float,257> sine_{};
    std::array<float,320> free_{},scale_{};
    uint32_t a_=0,b_=0,last_=0,age_=rate,decim_=0;
    float f_=220,ratio_=1.5f,depth_=0,morph_=0,mix_=0.3f;
    float env_=0,prevIn_=0,prevOut_=0,sa_=0,sb_=0,depthA_=0;
    float lock_=0,memory_=0; // bounded slow phase-field memory; audio owner only
    float wave(uint32_t p)const {
#if defined(__clang__)
#pragma clang fp contract(off)
#endif
        unsigned i=p>>24;
        float t=float((p>>8)&65535u)*(1.0f/65536.0f);
        return sine_[i]+t*(sine_[i+1]-sine_[i]);
    }
    static uint32_t step(float hz) {
        return uint32_t(std::clamp(hz,20.0f,3200.0f)*(4294967296.0f/float(rate)));
    }
public:
    struct Dynamics {uint32_t a,b;float force,memory;};
    Dynamics dynamics()const{return {a_,b_,lock_,memory_};} // audio-owner diagnostics, not cross-thread publication
    Engine(){
        // Frozen binary32 tables from M4 GCC 14.2, non-contracted baseline.
        // No runtime libm implementation can change the initial oscillator/pitch bits.
        static constexpr float sine[] = {
            0.0f, 0x1.921560p-6f, 0x1.91f660p-5f, 0x1.2d520ap-4f, 0x1.917a6cp-4f, 0x1.f564e6p-4f,
            0x1.2c8106p-3f, 0x1.5e2146p-3f, 0x1.8f8b84p-3f, 0x1.c0b826p-3f, 0x1.f19f9ap-3f, 0x1.111d28p-2f,
            0x1.294064p-2f, 0x1.4135cap-2f, 0x1.58f9a8p-2f, 0x1.708854p-2f, 0x1.87de2cp-2f, 0x1.9ef796p-2f,
            0x1.b5d100p-2f, 0x1.cc66eap-2f, 0x1.e2b5d4p-2f, 0x1.f8ba50p-2f, 0x1.07387ap-1f, 0x1.11eb34p-1f,
            0x1.1c73b4p-1f, 0x1.26d056p-1f, 0x1.30ff80p-1f, 0x1.3affa4p-1f, 0x1.44cf34p-1f, 0x1.4e6cacp-1f,
            0x1.57d694p-1f, 0x1.610b76p-1f, 0x1.6a09e6p-1f, 0x1.72d084p-1f, 0x1.7b5df4p-1f, 0x1.83b0e2p-1f,
            0x1.8bc806p-1f, 0x1.93a224p-1f, 0x1.9b3e04p-1f, 0x1.a29a7ap-1f, 0x1.a9b664p-1f, 0x1.b090a6p-1f,
            0x1.b72836p-1f, 0x1.bd7c0ap-1f, 0x1.c38b30p-1f, 0x1.c954b2p-1f, 0x1.ced7b0p-1f, 0x1.d4134ep-1f,
            0x1.d906bcp-1f, 0x1.ddb13cp-1f, 0x1.e21210p-1f, 0x1.e62890p-1f, 0x1.e9f416p-1f, 0x1.ed740ep-1f,
            0x1.f0a7f0p-1f, 0x1.f38f3ap-1f, 0x1.f6297ep-1f, 0x1.f87650p-1f, 0x1.fa7558p-1f, 0x1.fc2648p-1f,
            0x1.fd88dap-1f, 0x1.fe9cdap-1f, 0x1.ff621ep-1f, 0x1.ffd886p-1f, 0x1.000000p0f, 0x1.ffd886p-1f,
            0x1.ff621ep-1f, 0x1.fe9cdap-1f, 0x1.fd88dap-1f, 0x1.fc2646p-1f, 0x1.fa7558p-1f, 0x1.f87650p-1f,
            0x1.f6297cp-1f, 0x1.f38f3ap-1f, 0x1.f0a7f0p-1f, 0x1.ed740ep-1f, 0x1.e9f414p-1f, 0x1.e6288ep-1f,
            0x1.e21210p-1f, 0x1.ddb13cp-1f, 0x1.d906bcp-1f, 0x1.d4134cp-1f, 0x1.ced7b0p-1f, 0x1.c954b2p-1f,
            0x1.c38b2ep-1f, 0x1.bd7c0cp-1f, 0x1.b72834p-1f, 0x1.b090a4p-1f, 0x1.a9b660p-1f, 0x1.a29a7ap-1f,
            0x1.9b3e04p-1f, 0x1.93a222p-1f, 0x1.8bc808p-1f, 0x1.83b0e0p-1f, 0x1.7b5df0p-1f, 0x1.72d080p-1f,
            0x1.6a09e6p-1f, 0x1.610b74p-1f, 0x1.57d690p-1f, 0x1.4e6cacp-1f, 0x1.44cf32p-1f, 0x1.3affa0p-1f,
            0x1.30ff7ap-1f, 0x1.26d054p-1f, 0x1.1c73b2p-1f, 0x1.11eb30p-1f, 0x1.07387ap-1f, 0x1.f8ba4ap-2f,
            0x1.e2b5ccp-2f, 0x1.cc66ecp-2f, 0x1.b5d0fep-2f, 0x1.9ef78ep-2f, 0x1.87de20p-2f, 0x1.708854p-2f,
            0x1.58f9a4p-2f, 0x1.4135c0p-2f, 0x1.294066p-2f, 0x1.111d24p-2f, 0x1.f19f8ap-3f, 0x1.c0b810p-3f,
            0x1.8f8b82p-3f, 0x1.5e213ap-3f, 0x1.2c80f4p-3f, 0x1.f564ecp-4f, 0x1.917a60p-4f, 0x1.2d51eap-4f,
            0x1.91f5fap-5f, 0x1.92154cp-6f, -0x1.777a5cp-24f, -0x1.921608p-6f, -0x1.91f658p-5f, -0x1.2d5218p-4f,
            -0x1.917a8ep-4f, -0x1.f5651ap-4f, -0x1.2c810ap-3f, -0x1.5e2152p-3f, -0x1.8f8b9ap-3f, -0x1.c0b826p-3f,
            -0x1.f19fa0p-3f, -0x1.111d30p-2f, -0x1.294070p-2f, -0x1.4135ccp-2f, -0x1.58f9aep-2f, -0x1.70885ep-2f,
            -0x1.87de2ap-2f, -0x1.9ef79ap-2f, -0x1.b5d10ap-2f, -0x1.cc66f6p-2f, -0x1.e2b5d6p-2f, -0x1.f8ba54p-2f,
            -0x1.07387ep-1f, -0x1.11eb36p-1f, -0x1.1c73b6p-1f, -0x1.26d05ap-1f, -0x1.30ff80p-1f, -0x1.3affa4p-1f,
            -0x1.44cf36p-1f, -0x1.4e6cb0p-1f, -0x1.57d694p-1f, -0x1.610b78p-1f, -0x1.6a09eap-1f, -0x1.72d084p-1f,
            -0x1.7b5df4p-1f, -0x1.83b0dep-1f, -0x1.8bc806p-1f, -0x1.93a226p-1f, -0x1.9b3e06p-1f, -0x1.a29a7ep-1f,
            -0x1.a9b668p-1f, -0x1.b090acp-1f, -0x1.b72832p-1f, -0x1.bd7c0ap-1f, -0x1.c38b30p-1f, -0x1.c954b4p-1f,
            -0x1.ced7b2p-1f, -0x1.d41350p-1f, -0x1.d906c2p-1f, -0x1.ddb13ap-1f, -0x1.e21210p-1f, -0x1.e62890p-1f,
            -0x1.e9f416p-1f, -0x1.ed7410p-1f, -0x1.f0a7f2p-1f, -0x1.f38f3ep-1f, -0x1.f6297cp-1f, -0x1.f87650p-1f,
            -0x1.fa7558p-1f, -0x1.fc2648p-1f, -0x1.fd88dap-1f, -0x1.fe9cdcp-1f, -0x1.ff621ep-1f, -0x1.ffd886p-1f,
            -0x1.000000p0f, -0x1.ffd886p-1f, -0x1.ff621ep-1f, -0x1.fe9cdap-1f, -0x1.fd88dap-1f, -0x1.fc2646p-1f,
            -0x1.fa7558p-1f, -0x1.f87650p-1f, -0x1.f6297cp-1f, -0x1.f38f3ap-1f, -0x1.f0a7eep-1f, -0x1.ed740cp-1f,
            -0x1.e9f412p-1f, -0x1.e62890p-1f, -0x1.e21210p-1f, -0x1.ddb13ap-1f, -0x1.d906bap-1f, -0x1.d4134ap-1f,
            -0x1.ced7aap-1f, -0x1.c954acp-1f, -0x1.c38b30p-1f, -0x1.bd7c0ap-1f, -0x1.b72832p-1f, -0x1.b090a2p-1f,
            -0x1.a9b65ep-1f, -0x1.a29a74p-1f, -0x1.9b3e06p-1f, -0x1.93a224p-1f, -0x1.8bc806p-1f, -0x1.83b0dep-1f,
            -0x1.7b5deep-1f, -0x1.72d07ep-1f, -0x1.6a09dep-1f, -0x1.610b78p-1f, -0x1.57d694p-1f, -0x1.4e6caap-1f,
            -0x1.44cf2ep-1f, -0x1.3aff9ep-1f, -0x1.30ff78p-1f, -0x1.26d04cp-1f, -0x1.1c73b6p-1f, -0x1.11eb36p-1f,
            -0x1.073878p-1f, -0x1.f8ba46p-2f, -0x1.e2b5c6p-2f, -0x1.cc66d8p-2f, -0x1.b5d0ecp-2f, -0x1.9ef798p-2f,
            -0x1.87de2ap-2f, -0x1.70884ep-2f, -0x1.58f99ep-2f, -0x1.4135bcp-2f, -0x1.294050p-2f, -0x1.111d0ep-2f,
            -0x1.f19f9ep-3f, -0x1.c0b824p-3f, -0x1.8f8b78p-3f, -0x1.5e212ep-3f, -0x1.2c80e8p-3f, -0x1.f56494p-4f,
            -0x1.917a08p-4f, -0x1.2d5212p-4f, -0x1.91f64cp-5f, -0x1.9214eep-6f,
        };
        static constexpr float freePitch[] = {
            0x1.05a028p7f, 0x1.070cf8p7f, 0x1.087bc8p7f, 0x1.09ec94p7f, 0x1.0b5f64p7f, 0x1.0cd438p7f,
            0x1.0e4b14p7f, 0x1.0fc3fep7f, 0x1.113ef2p7f, 0x1.12bbf6p7f, 0x1.143b10p7f, 0x1.15bc3ep7f,
            0x1.173f86p7f, 0x1.18c4e8p7f, 0x1.1a4c6cp7f, 0x1.1bd610p7f, 0x1.1d61dcp7f, 0x1.1eefccp7f,
            0x1.207fe8p7f, 0x1.221234p7f, 0x1.23a6b0p7f, 0x1.253d5ep7f, 0x1.26d646p7f, 0x1.287166p7f,
            0x1.2a0ec4p7f, 0x1.2bae62p7f, 0x1.2d5044p7f, 0x1.2ef46cp7f, 0x1.309ae0p7f, 0x1.3243a0p7f,
            0x1.33eeaep7f, 0x1.359c12p7f, 0x1.374bcep7f, 0x1.38fde0p7f, 0x1.3ab254p7f, 0x1.3c6924p7f,
            0x1.3e225cp7f, 0x1.3fddf8p7f, 0x1.419bfep7f, 0x1.435c76p7f, 0x1.451f5ep7f, 0x1.46e4b6p7f,
            0x1.48ac8cp7f, 0x1.4a76dap7f, 0x1.4c43aap7f, 0x1.4e12fcp7f, 0x1.4fe4d2p7f, 0x1.51b934p7f,
            0x1.539022p7f, 0x1.5569a0p7f, 0x1.5745b4p7f, 0x1.59245ep7f, 0x1.5b05a4p7f, 0x1.5ce98ap7f,
            0x1.5ed012p7f, 0x1.60b940p7f, 0x1.62a51ap7f, 0x1.6493a0p7f, 0x1.6684d6p7f, 0x1.6878c4p7f,
            0x1.6a6f6cp7f, 0x1.6c68d0p7f, 0x1.6e64f2p7f, 0x1.7063dcp7f, 0x1.72658ep7f, 0x1.746a0ap7f,
            0x1.767156p7f, 0x1.787b78p7f, 0x1.7a8872p7f, 0x1.7c984ap7f, 0x1.7eab00p7f, 0x1.80c098p7f,
            0x1.82d91cp7f, 0x1.84f48ap7f, 0x1.8712e8p7f, 0x1.89343ap7f, 0x1.8b5886p7f, 0x1.8d7fcep7f,
            0x1.8faa14p7f, 0x1.91d762p7f, 0x1.9407b8p7f, 0x1.963b1cp7f, 0x1.987192p7f, 0x1.9aab1ep7f,
            0x1.9ce7c2p7f, 0x1.9f2788p7f, 0x1.a16a6ep7f, 0x1.a3b07cp7f, 0x1.a5f9b6p7f, 0x1.a8461ep7f,
            0x1.aa95bcp7f, 0x1.ace894p7f, 0x1.af3ea8p7f, 0x1.b197fep7f, 0x1.b3f49cp7f, 0x1.b65484p7f,
            0x1.b8b7bcp7f, 0x1.bb1e48p7f, 0x1.bd882cp7f, 0x1.bff570p7f, 0x1.c26616p7f, 0x1.c4da20p7f,
            0x1.c75198p7f, 0x1.c9cc82p7f, 0x1.cc4ae0p7f, 0x1.ceccb6p7f, 0x1.d1520cp7f, 0x1.d3dae8p7f,
            0x1.d6674ap7f, 0x1.d8f73cp7f, 0x1.db8abep7f, 0x1.de21dap7f, 0x1.e0bc92p7f, 0x1.e35aecp7f,
            0x1.e5fceep7f, 0x1.e8a29cp7f, 0x1.eb4bf8p7f, 0x1.edf90cp7f, 0x1.f0a9d8p7f, 0x1.f35e6ap7f,
            0x1.f616bep7f, 0x1.f8d2dep7f, 0x1.fb92d0p7f, 0x1.fe5696p7f, 0x1.008f1ap8f, 0x1.01f4dcp8f,
            0x1.035c8ep8f, 0x1.04c638p8f, 0x1.0631dap8f, 0x1.079f74p8f, 0x1.090f0ep8f, 0x1.0a80aap8f,
            0x1.0bf446p8f, 0x1.0d69ecp8f, 0x1.0ee198p8f, 0x1.105b52p8f, 0x1.11d71ap8f, 0x1.1354f4p8f,
            0x1.14d4e2p8f, 0x1.1656e6p8f, 0x1.17db08p8f, 0x1.196144p8f, 0x1.1ae9a2p8f, 0x1.1c741ep8f,
            0x1.1e00c6p8f, 0x1.1f8f96p8f, 0x1.212090p8f, 0x1.22b3bcp8f, 0x1.244918p8f, 0x1.25e0acp8f,
            0x1.277a72p8f, 0x1.29167ap8f, 0x1.2ab4bep8f, 0x1.2c5544p8f, 0x1.2df810p8f, 0x1.2f9d22p8f,
            0x1.314480p8f, 0x1.32ee2ap8f, 0x1.349a28p8f, 0x1.36487cp8f, 0x1.37f928p8f, 0x1.39ac2cp8f,
            0x1.3b6192p8f, 0x1.3d1956p8f, 0x1.3ed382p8f, 0x1.409018p8f, 0x1.424f16p8f, 0x1.441086p8f,
            0x1.45d468p8f, 0x1.479ac0p8f, 0x1.496392p8f, 0x1.4b2ee2p8f, 0x1.4cfcb0p8f, 0x1.4ecd04p8f,
            0x1.509fe0p8f, 0x1.527544p8f, 0x1.544d3ap8f, 0x1.5627bep8f, 0x1.5804dcp8f, 0x1.59e490p8f,
            0x1.5bc6e4p8f, 0x1.5dabd4p8f, 0x1.5f936ap8f, 0x1.617dacp8f, 0x1.636a94p8f, 0x1.655a32p8f,
            0x1.674c7cp8f, 0x1.694182p8f, 0x1.6b393ep8f, 0x1.6d33bcp8f, 0x1.6f30fap8f, 0x1.7130fep8f,
            0x1.7333d0p8f, 0x1.75396cp8f, 0x1.7741dcp8f, 0x1.794d1ep8f, 0x1.7b5b40p8f, 0x1.7d6c38p8f,
            0x1.7f8018p8f, 0x1.8196dap8f, 0x1.83b086p8f, 0x1.85cd22p8f, 0x1.87ecaep8f, 0x1.8a0f30p8f,
            0x1.8c34acp8f, 0x1.8e5d28p8f, 0x1.9088a4p8f, 0x1.92b726p8f, 0x1.94e8b6p8f, 0x1.971d54p8f,
            0x1.995504p8f, 0x1.9b8fccp8f, 0x1.9dcdb2p8f, 0x1.a00eb6p8f, 0x1.a252e0p8f, 0x1.a49a30p8f,
            0x1.a6e4aep8f, 0x1.a93260p8f, 0x1.ab8348p8f, 0x1.add76cp8f, 0x1.b02eccp8f, 0x1.b28972p8f,
            0x1.b4e760p8f, 0x1.b7489cp8f, 0x1.b9ad28p8f, 0x1.bc1508p8f, 0x1.be8046p8f, 0x1.c0eee2p8f,
            0x1.c360e4p8f, 0x1.c5d64cp8f, 0x1.c84f26p8f, 0x1.cacb6ep8f, 0x1.cd4b30p8f, 0x1.cfce6cp8f,
            0x1.d2552cp8f, 0x1.d4df70p8f, 0x1.d76d3ep8f, 0x1.d9fe9cp8f, 0x1.dc938ep8f, 0x1.df2c1cp8f,
            0x1.e1c846p8f, 0x1.e46818p8f, 0x1.e70b8ep8f, 0x1.e9b2b4p8f, 0x1.ec5d8ep8f, 0x1.ef0c1ep8f,
            0x1.f1be6ep8f, 0x1.f4747cp8f, 0x1.f72e58p8f, 0x1.f9ebfcp8f, 0x1.fcad74p8f, 0x1.ff72c4p8f,
            0x1.011df8p9f, 0x1.028480p9f, 0x1.03ecfcp9f, 0x1.05576ep9f, 0x1.06c3dcp9f, 0x1.083240p9f,
            0x1.09a2a8p9f, 0x1.0b1512p9f, 0x1.0c897ep9f, 0x1.0dfff2p9f, 0x1.0f7872p9f, 0x1.10f2fep9f,
            0x1.126f96p9f, 0x1.13ee46p9f, 0x1.156f0ap9f, 0x1.16f1e8p9f, 0x1.1876dep9f, 0x1.19fdf4p9f,
            0x1.1b872cp9f, 0x1.1d1284p9f, 0x1.1ea00ap9f, 0x1.202fb8p9f, 0x1.21c194p9f, 0x1.23559cp9f,
            0x1.24ebdcp9f, 0x1.268452p9f, 0x1.281efcp9f, 0x1.29bbeap9f, 0x1.2b5b14p9f, 0x1.2cfc82p9f,
            0x1.2ea036p9f, 0x1.304634p9f, 0x1.31ee7ep9f, 0x1.339914p9f, 0x1.354600p9f, 0x1.36f544p9f,
            0x1.38a6e2p9f, 0x1.3a5ad8p9f, 0x1.3c1130p9f, 0x1.3dc9ecp9f, 0x1.3f850ep9f, 0x1.414298p9f,
            0x1.430292p9f, 0x1.44c4fep9f, 0x1.4689d8p9f, 0x1.48512ep9f, 0x1.4a1b00p9f, 0x1.4be74ep9f,
            0x1.4db61cp9f, 0x1.4f8774p9f, 0x1.515b54p9f, 0x1.5331bap9f, 0x1.550ab8p9f, 0x1.56e648p9f,
            0x1.58c46ep9f, 0x1.5aa52cp9f, 0x1.5c888cp9f, 0x1.5e6e8ep9f, 0x1.605734p9f, 0x1.624284p9f,
            0x1.643080p9f, 0x1.662130p9f, 0x1.681490p9f, 0x1.6a0aacp9f, 0x1.6c0384p9f, 0x1.6dff1cp9f,
            0x1.6ffd74p9f, 0x1.71fe96p9f,
        };
        static constexpr float scalePitch[] = {
            0x1.05a028p7f, 0x1.25aa32p7f, 0x1.372084p7f, 0x1.5d3a70p7f, 0x1.87fedap7f, 0x1.b80006p7f,
            0x1.d229f2p7f, 0x1.05a028p8f, 0x1.25aa32p8f, 0x1.372084p8f, 0x1.5d3a70p8f, 0x1.87fedap8f,
            0x1.b80006p8f, 0x1.d229f4p8f, 0x1.05a028p9f, 0x1.25aa34p9f, 0x1.372084p9f, 0x1.5d3a72p9f,
        };
        for(unsigned i=0;i<256;++i)sine_[i]=sine[i];
        sine_[256]=sine_[0];
        for(unsigned x=0;x<320;++x){free_[x]=freePitch[x];scale_[x]=scalePitch[x*18/320];}
    }
    // Audio owner only. No allocations, locks, I/O or display.
    void render(uint32_t word,int16_t* out,std::size_t n,Points* points=nullptr) {
#if defined(__clang__)
#pragma clang fp contract(off)
#endif
        if(word!=last_){age_=0;last_=word;}
        const auto c=Control::decode(word);const auto& p=patches[c.preset];
        const float v=1.0f-float(c.y)/207.0f;
        const float targetF=c.quant?scale_[c.x]:free_[c.x];
        const unsigned harmonic=p.ratio>=1.75f?2u:1u;
        const float targetRatio=c.topology==3?float(harmonic)+p.detune:p.ratio+(c.alt?0.16f*(v-0.5f):p.detune);
        const float targetDepth=p.couple*(c.alt?0.30f+0.70f*v:v)*0.28f;
        const float targetA=c.topology==0?targetDepth:0.0f;
        const float targetB=c.topology==1||c.topology==3?0.0f:targetDepth;
        const float targetLock=c.topology==3?(2.0f*v-1.0f)*(0.25f+0.60f*p.couple):0.0f;
        const float targetMorph=c.alt?p.morph:std::min(0.62f,p.morph*(0.35f+0.65f*v));
        for(std::size_t i=0;i<n;++i){
            const bool gate=c.gate&&!c.panic&&age_<rate*120/1000;
            if(age_<rate)++age_;
            f_+=(targetF-f_)*0.006f;ratio_+=(targetRatio-ratio_)*0.006f;
            depth_+=(targetB-depth_)*0.006f;depthA_+=(targetA-depthA_)*0.006f;morph_+=(targetMorph-morph_)*0.006f;
            mix_+=(p.mix-mix_)*0.006f;
            if(c.topology==3){
                lock_+=(targetLock-lock_)*0.004f;
                const uint32_t lag=uint32_t(int32_t(memory_*268435456.0f));
                const uint32_t relative=b_-harmonic*a_+lag;
                const float error=wave(relative);
                memory_+=(error-memory_)*0.00025f;
                // M adds a second well; attraction/repulsion share the same causal orbit.
                const float force=lock_*(error+(c.alt?0.55f*wave(relative+relative):0.0f));
                a_+=step(f_*(1.0f+0.18f*force));
                b_+=step(f_*(ratio_-force));
            }else{
                lock_=memory_=0;
                a_+=step(f_*(1.0f+depthA_*sb_));
                b_+=step(f_*ratio_*(1.0f+depth_*sa_));
            }
            sa_=wave(a_);sb_=wave(b_);
            float wa=sa_+(wave(a_+a_)-sa_)*morph_;
            float wb=sb_+(wave(b_+b_)-sb_)*morph_;
            if(c.panic){env_=0;lock_=memory_=0;}
            else if(gate)env_=std::min(1.0f,env_+1.0f/240.0f);
            else env_=std::max(0.0f,env_-1.0f/360.0f);
            if(env_==0){prevIn_=prevOut_=0;out[i]=0;}
            else {
                const float input=((1.0f-mix_)*wa+mix_*wb)*env_;
                const float hp=input-prevIn_+0.995f*prevOut_;
                prevIn_=input;prevOut_=hp;
                out[i]=int16_t(std::clamp(hp*5800.0f,-7800.0f,7800.0f));
            }
            if((++decim_&7u)==0&&points){
                float x=160.0f+145.0f*wa*env_,y=104.0f-94.0f*wb*env_;
                points->push({uint16_t(std::clamp(x,0.0f,319.0f)),
                              uint16_t(std::clamp(y,0.0f,207.0f))});
            }
        }
    }
};
#if defined(_MSC_VER)
#pragma float_control(pop)
#elif defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
class Trace {
    std::array<Point,128> history_{};
    unsigned end_=0,count_=0;
public:
    void drain(Points& p) {
        Point v;for(unsigned i=0;i<256&&p.pop(v);++i){
            history_[end_]=v;end_=(end_+1)&127u;count_=std::min(128u,count_+1);
        }
    }
    static uint16_t dim(uint16_t rgb,unsigned level){
        return uint16_t((((rgb>>11)*level/8)<<11)|
            ((((rgb>>5)&63)*level/8)<<5)|((rgb&31)*level/8));
    }
    static unsigned button(unsigned x) {
        return std::min(x/32,9u);
    }
    void row(const Control& c,unsigned y,uint16_t* dst)const {
        if(y>=height)return;
        const auto color=patches[std::min(c.preset,5u)].color;
        for(unsigned x=0;x<width;++x){
            if(y<field){
                dst[x]=(x==160||y==104)?0x2947:((x%40==0||y%26==0)?0x18a4:0x0842);
            } else {
                unsigned b=button(x);
                bool sel=b==c.preset||(b==6&&c.quant)||(b==7&&c.alt)||(b==8&&c.loop)||(b==9&&c.panic);
                uint16_t ink=b<6?patches[b].color:(b==9?0xf986:(b==8&&c.loop==2?0xf986:0xadb5));
                bool edge=x==0||button(x-1)!=b||y==field||y==239;
                dst[x]=edge?0x0000:dim(ink,sel?4:1);
            }
        }
        if(y<field){
            for(unsigned i=0;i<count_;++i){
                const auto p=history_[(end_+128-count_+i)&127u];
                if(p.x>=width||p.y>=field)continue;
                const auto ink=dim(color,1+i*7/std::max(1u,count_-1));
                // Connect only nearby consecutive actual-state samples; no invented long chords.
                if(i>0){
                    const auto q=history_[(end_+128-count_+i-1)&127u];
                    if(q.x<width&&q.y<field){
                        const int dx=int(p.x)-int(q.x),dy=int(p.y)-int(q.y);
                        if(std::abs(dx)<=40&&std::abs(dy)<=40&&int(y)>=std::min(int(p.y),int(q.y))&&int(y)<=std::max(int(p.y),int(q.y))){
                            if(dy==0){
                                for(unsigned x=std::min(p.x,q.x);x<=std::max(p.x,q.x);++x)dst[x]=ink;
                            }else{
                                const int x=int(q.x)+dx*(int(y)-int(q.y))/dy;
                                dst[x]=ink;
                            }
                        }
                    }
                }
                if(std::abs(int(y)-int(p.y))<=1){
                    for(int dx=-1;dx<=1;++dx){
                        int x=int(p.x)+dx;if(x>=0&&x<int(width))dst[x]=ink;
                    }
                }
            }
            if(c.topology==3&&y==104){
                const uint16_t ink=c.y<96?0x07ff:c.y>112?0xf81f:0x7bef;
                for(unsigned x=12;x<308;++x)if((x%16)<6)dst[x]=ink;
            }
            if(c.gate&&c.x<width&&c.y<field&&std::abs(int(y)-int(c.y))<=4){
                for(int x=std::max(0,int(c.x)-4);x<=std::min(319,int(c.x)+4);++x)
                    if(x==int(c.x)||y==c.y)dst[x]=0xffff;
            }
        } else {
            constexpr uint8_t glyph[10][7]={{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
              {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
              {14,16,16,30,17,17,14},{14,17,17,17,21,18,13},
              {17,27,21,21,17,17,17},{30,17,17,30,20,18,17},{17,17,10,4,10,17,17}};
            constexpr unsigned start[]={0,32,64,96,128,160,192,224,256,288};
            if(y>=211&&y<=214){
                // M: one bar = independent, two = A drives B, three = mutual.
                unsigned bars=c.topology==3?4u:c.topology==1?1u:(c.topology==2?2u:3u);
                for(unsigned i=0;i<bars;++i)for(unsigned k=0;k<4;++k)dst[228+7*i+k]=0xffff;
            }
            if(c.loop==3&&y>=211&&y<=214){
                for(unsigned i=0;i<std::min(c.loopRate,2u)+1;++i){
                    unsigned x=c.loopReverse?281-7*i:260+7*i;
                    for(unsigned k=0;k<4;++k)dst[x+k]=0xffff;
                }
            }
            if(y>=217&&y<231)for(unsigned b=0;b<10;++b){
                unsigned bits=glyph[b][(y-217)/2];
                for(unsigned k=0;k<5;++k)if(bits&(16u>>k)){
                    dst[start[b]+12+2*k]=0xffff;dst[start[b]+13+2*k]=0xffff;
                }
            }
        }
    }
};
} // namespace phase
