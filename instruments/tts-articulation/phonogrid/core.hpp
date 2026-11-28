#pragma once
#include "../common/speech.hpp"
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>

namespace phonogrid {
using namespace ttsart;

constexpr unsigned kSteps = 16;
constexpr unsigned kGridBottom = 160;
constexpr unsigned kExpressBottom = 208;

struct Step {
    Phone phone = Phone::SIL;
    std::int8_t pitch = 0;
    std::uint8_t duration = 128;
    std::uint8_t stress = 150;
    std::uint8_t transition = 80;
};

struct Grid {
    std::array<Step,kSteps> step{};
    std::uint32_t generation = 0;
};

enum class Layer : std::uint8_t { Pitch, Duration, Stress, Transition };

struct Control {
    bool play = false;
    bool loop = true;
    bool panic = true;
    Layer layer = Layer::Pitch;
    std::uint16_t base_pitch_hz = 145;
    std::uint16_t tempo = 100;
    std::uint32_t sequence = 0;
};

inline Grid factory_grid() {
    Grid g{};
    constexpr std::array<Phone,16> phones{
        Phone::HH,Phone::EE,Phone::RR,Phone::OO,
        Phone::SIL,Phone::SS,Phone::AA,Phone::NN,
        Phone::TT,Phone::EE,Phone::KK,Phone::SIL,
        Phone::MM,Phone::OO,Phone::RR,Phone::FF
    };
    for (std::size_t i=0;i<g.step.size();++i) {
        g.step[i]=Step{phones[i],std::int8_t((int(i%7)-3)*2),
                       std::uint8_t(92+(i%4)*24),std::uint8_t(120+(i%3)*48),
                       std::uint8_t(48+(i%5)*32)};
    }
    return g;
}

inline void import_phrase(Grid& grid, const Phrase& phrase) {
    for (auto& s:grid.step) s=Step{};
    if (!phrase.count) { ++grid.generation; return; }
    for (unsigned i=0;i<kSteps && i<phrase.count;++i) {
        const auto& t=phrase.token[i];
        grid.step[i].phone=t.phone;
        grid.step[i].pitch=t.pitch;
        grid.step[i].duration=std::uint8_t(std::clamp<int>((int(t.ms)-60)*255/400,0,255));
        grid.step[i].stress=t.stress;
        grid.step[i].transition=96;
    }
    ++grid.generation;
}

class Surface {
    bool down_=false;
    std::uint32_t rng_=0x514e7a21u;
    static Phone row_phone(unsigned row) {
        constexpr std::array<Phone,8> p{
            Phone::AA,Phone::EE,Phone::OO,Phone::MM,
            Phone::FF,Phone::SS,Phone::KK,Phone::RR
        };
        return p[std::min(7u,row)];
    }
    static unsigned step_at(int x) { return std::min(15u,unsigned(std::clamp(x,0,319))*16u/320u); }
    void edit_expression(int x,int y) {
        auto& s=grid.step[step_at(x)];
        const unsigned v=std::min(255u,unsigned(std::clamp(y,160,207)-160)*255u/47u);
        switch(c.layer) {
            case Layer::Pitch: s.pitch=std::int8_t(12-int(v)*24/255); break;
            case Layer::Duration: s.duration=std::uint8_t(255u-v); break;
            case Layer::Stress: s.stress=std::uint8_t(255u-v); break;
            case Layer::Transition: s.transition=std::uint8_t(255u-v); break;
        }
        ++grid.generation;
    }
public:
    Control c{};
    Grid grid=factory_grid();

    void mutate() {
        rng_^=rng_<<13;rng_^=rng_>>17;rng_^=rng_<<5;
        const unsigned i=(rng_>>8)&15u;
        auto& s=grid.step[i];
        switch((rng_>>4)&3u) {
            case 0: {
                constexpr std::array<Phone,10> p{Phone::AA,Phone::AE,Phone::EE,Phone::IH,Phone::OO,
                                                  Phone::UH,Phone::MM,Phone::SS,Phone::KK,Phone::RR};
                s.phone=p[(rng_>>16)%p.size()];
            } break;
            case 1: s.pitch=std::int8_t(std::clamp<int>(int(s.pitch)+int((rng_>>20)%7)-3,-12,12)); break;
            case 2: s.duration=std::uint8_t(48u+((rng_>>12)%208u)); break;
            case 3: s.transition=std::uint8_t((rng_>>9)&255u); break;
        }
        ++grid.generation;
    }

    void touch(bool down,int x,int y) {
        x=std::clamp(x,0,319);y=std::clamp(y,0,239);
        if (down) {
            c.panic=false;
            if (y<int(kGridBottom)) {
                const unsigned col=step_at(x);
                const unsigned row=std::min(7u,unsigned(y)*8u/kGridBottom);
                grid.step[col].phone=row_phone(row);
                grid.step[col].stress=std::max<std::uint8_t>(grid.step[col].stress,140);
                ++grid.generation;
            } else if (y<int(kExpressBottom)) {
                edit_expression(x,y);
            } else if (!down_) {
                const unsigned b=std::min(4u,unsigned(x)*5u/kWidth);
                if (b==0) c.play=!c.play;
                else if (b==1) c.loop=!c.loop;
                else if (b==2) mutate();
                else if (b==3) c.layer=Layer((unsigned(c.layer)+1u)&3u);
                else { c.panic=true;c.play=false; }
            }
        }
        down_=down;
        ++c.sequence;
    }

    void cancel(){down_=false;c.panic=true;c.play=false;++c.sequence;}
};

class Engine {
    FormantVoice voice_;
    unsigned index_=0;
    std::uint32_t remaining_=0,total_=1;
    Phone previous_=Phone::SIL;
    std::uint32_t generation_=0;
    std::atomic<std::uint32_t> playhead_{0};
    std::uint32_t quantum_remaining_=0;
    VoiceControl quantum_control_{};
    static float semitone(float base,int semis){return base*std::pow(2.0f,float(semis)/12.0f);}
    static std::uint32_t step_samples(const Step& s,const Control& c) {
        const unsigned ms=60u+unsigned(s.duration)*400u/255u;
        const unsigned tempo=std::clamp<unsigned>(c.tempo,40u,220u);
        return std::max(1u, (ms*kRate*100u)/(1000u*tempo));
    }
public:
    void reset(){voice_.reset();index_=0;remaining_=0;total_=1;previous_=Phone::SIL;generation_=0;playhead_=0;quantum_remaining_=0;}
    std::uint32_t snapshot() const {return voice_.snapshot();}
    unsigned playhead() const {return playhead_.load(std::memory_order_acquire)&31u;}

    void render(const Control& c,const Grid& grid,std::int16_t* out,std::size_t n) {
        if (!out) return;
        if (c.panic || !c.play) {
            voice_.render({Phone::SIL,0,150,0,0,0,0,false,c.panic},out,n);
            if(c.panic){index_=0;remaining_=0;playhead_.store(0,std::memory_order_release);}
            return;
        }
        if (generation_!=grid.generation && remaining_==0) generation_=grid.generation;
        std::size_t done=0;
        while(done<n) {
            if (remaining_==0) {
                if (index_>=kSteps) {
                    if(c.loop) index_=0;
                    else {std::fill(out+done,out+n,std::int16_t(0));return;}
                }
                const auto& s=grid.step[index_];
                total_=remaining_=step_samples(s,c);
                playhead_.store(index_,std::memory_order_release);
                ++index_;
            }
            const unsigned current=(index_+kSteps-1u)%kSteps;
            const auto& s=grid.step[current];
            if (quantum_remaining_==0) {
                const auto& d=phone_def(s.phone);
                const auto& pd=phone_def(previous_);
                const float progress=1.0f-float(remaining_)/float(std::max(1u,total_));
                const float transition_window=std::max(0.02f,float(s.transition)/255.0f);
                const float t=std::clamp(progress/transition_window,0.0f,1.0f);
                quantum_control_={};
                quantum_control_.phone=s.phone;
                quantum_control_.pitch_hz=semitone(float(c.base_pitch_hz),s.pitch);
                quantum_control_.effort=std::clamp(0.25f+float(s.stress)/300.0f,0.0f,1.0f);
                quantum_control_.breath=phone_def(s.phone).noise*0.15f;
                quantum_control_.gate=s.phone!=Phone::SIL;
                quantum_control_.panic=false;
                quantum_control_.direct_f1=pd.f1+(d.f1-pd.f1)*t;
                quantum_control_.direct_f2=pd.f2+(d.f2-pd.f2)*t;
                quantum_remaining_=std::min<std::uint32_t>(32u,remaining_);
            }
            const std::size_t chunk=std::min<std::size_t>({n-done,std::size_t(remaining_),std::size_t(quantum_remaining_)});
            voice_.render(quantum_control_,out+done,chunk);
            remaining_-=std::uint32_t(chunk);quantum_remaining_-=std::uint32_t(chunk);done+=chunk;
            if(remaining_==0){previous_=s.phone;quantum_remaining_=0;}
        }
    }
};

inline Phone row_phone_for_render(unsigned row);

inline std::uint16_t layer_colour(Layer l) {
    switch(l) {
        case Layer::Pitch:return 0x07ff;
        case Layer::Duration:return 0xffe0;
        case Layer::Stress:return 0xf81f;
        case Layer::Transition:return 0x07e0;
    }
    return 0xffff;
}

inline unsigned express_y(const Step& s,Layer l) {
    unsigned v=0;
    switch(l) {
        case Layer::Pitch:v=unsigned(std::clamp<int>(12-int(s.pitch),0,24))*255u/24u;break;
        case Layer::Duration:v=255u-s.duration;break;
        case Layer::Stress:v=255u-s.stress;break;
        case Layer::Transition:v=255u-s.transition;break;
    }
    return 160u+v*47u/255u;
}

inline void row(const Control& c,const Grid& grid,unsigned playhead,std::uint32_t voice_snapshot,unsigned y,std::uint16_t* dst) {
    if(!dst||y>=kHeight)return;
    for(unsigned x=0;x<kWidth;++x)dst[x]=0x0842;
    if(y<kGridBottom){
        const unsigned r=std::min(7u,y*8u/kGridBottom);
        for(unsigned x=0;x<kWidth;++x){
            const unsigned col=std::min(15u,x*16u/kWidth);
            const unsigned row0=r*kGridBottom/8u,row1=(r+1u)*kGridBottom/8u;
            const auto& s=grid.step[col];
            const bool active=col==playhead&&c.play&&!c.panic;
            const bool edge=(x==0)||((x-1)*16u/kWidth!=col)||y==row0||y+1==row1;
            const Phone cellPhone=s.phone;
            const bool matching=row_phone_for_render(r)==cellPhone;
            const auto ink=phone_def(cellPhone).colour;
            dst[x]=edge?0x0000:(matching?dim565(ink,active?8:5):dim565(ink,active?3:1));
        }
        const unsigned amp=(voice_snapshot>>20)&255u;
        if(playhead<16 && y<10u+amp*kGridBottom/255u){
            const unsigned x0=playhead*20u;
            for(unsigned x=x0+8;x<std::min(320u,x0+12u);++x)dst[x]=0xffff;
        }
    } else if(y<kExpressBottom){
        const auto ink=layer_colour(c.layer);
        for(unsigned col=0;col<kSteps;++col){
            const unsigned x0=col*20u,x1=x0+19u;
            const unsigned yy=express_y(grid.step[col],c.layer);
            if(std::abs(int(y)-int(yy))<=2)for(unsigned x=x0+2;x<x1-1;++x)dst[x]=ink;
            if(y==160||y==207)for(unsigned x=x0;x<=x1;++x)dst[x]=0x2104;
        }
    } else {
        for(unsigned x=0;x<kWidth;++x){
            const unsigned b=std::min(4u,x*5u/kWidth);
            const bool sel=(b==0&&c.play)||(b==1&&c.loop)||(b==3);
            const auto ink=b==4?0xf800:(b==2?0xfd20:(b==3?layer_colour(c.layer):0xbdd7));
            const bool edge=(x==0)||((x-1)*5u/kWidth!=b)||y==kExpressBottom||y==kHeight-1;
            dst[x]=edge?0x0000:dim565(ink,(b==3||sel)?7:2);
        }
    }
}

inline Phone row_phone_for_render(unsigned row) {
    constexpr std::array<Phone,8> p{
        Phone::AA,Phone::EE,Phone::OO,Phone::MM,
        Phone::FF,Phone::SS,Phone::KK,Phone::RR
    };
    return p[std::min(7u,row)];
}

} // namespace phonogrid
