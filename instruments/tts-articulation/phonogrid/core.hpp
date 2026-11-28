#pragma once
#include "../common/speech.hpp"
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>

namespace phonogrid {
using namespace ttsart;

constexpr unsigned kSteps = 16;
constexpr unsigned kPages = 3;
constexpr unsigned kSequenceSteps = kSteps * kPages;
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
    std::array<Step,kSequenceSteps> step{};
    std::uint8_t used_steps = kSteps;
    std::uint8_t page_count = 1;
    std::uint8_t edit_page = 0;
    ParseOutcome import_outcome = ParseOutcome::Valid;
    std::uint32_t generation = 0;
};

enum class Layer : std::uint8_t { Pitch, Duration, Stress, Transition };
enum class PlaybackState : std::uint8_t { Stopped, Playing, Paused, Completed, Looping, Cancelled, Restarted };

struct Control {
    bool play = false;
    bool loop = true;
    bool panic = true;
    Layer layer = Layer::Pitch;
    std::uint8_t phone_bank = 0;
    std::uint16_t base_pitch_hz = 145;
    std::uint16_t tempo = 100;
    std::uint32_t restart_revision = 0;
    std::uint32_t sequence = 0;
};

struct ImportResult {
    std::uint8_t accepted = 0;
    std::uint8_t pages = 1;
    ParseOutcome outcome = ParseOutcome::Empty;
    bool truncated = false;
};

inline Grid factory_grid() {
    Grid g{};
    constexpr std::array<Phone,16> phones{
        Phone::HH,Phone::EE,Phone::RR,Phone::OO,
        Phone::SIL,Phone::SS,Phone::AA,Phone::NN,
        Phone::TT,Phone::EE,Phone::KK,Phone::SIL,
        Phone::MM,Phone::OO,Phone::RR,Phone::FF
    };
    for (std::size_t i=0;i<phones.size();++i) {
        g.step[i]=Step{phones[i],std::int8_t((int(i%7)-3)*2),
                       std::uint8_t(92+(i%4)*24),std::uint8_t(120+(i%3)*48),
                       std::uint8_t(48+(i%5)*32)};
    }
    g.used_steps=kSteps;g.page_count=1;g.edit_page=0;g.import_outcome=ParseOutcome::Valid;
    return g;
}

inline ImportResult import_phrase(Grid& grid, const Phrase& phrase, ParseOutcome outcome=ParseOutcome::Valid) {
    for (auto& s:grid.step) s=Step{};
    const unsigned accepted=std::min<unsigned>(phrase.count,kSequenceSteps);
    for (unsigned i=0;i<accepted;++i) {
        const auto& t=phrase.token[i];
        grid.step[i].phone=t.phone;
        grid.step[i].pitch=t.pitch;
        grid.step[i].duration=std::uint8_t(std::clamp<int>((int(t.ms)-60)*255/400,0,255));
        grid.step[i].stress=t.stress;
        grid.step[i].transition=96;
    }
    grid.used_steps=std::uint8_t(accepted);
    grid.page_count=std::uint8_t(std::max(1u,(accepted+kSteps-1u)/kSteps));
    grid.edit_page=0;
    grid.import_outcome=outcome;
    ++grid.generation;
    return {std::uint8_t(accepted),grid.page_count,outcome,outcome==ParseOutcome::Truncated||phrase.count>kSequenceSteps};
}

inline ImportResult import_phrase(Grid& grid, const ParseResult& parsed) {
    return import_phrase(grid,parsed.phrase,parsed.outcome);
}

inline constexpr unsigned kPhoneBanks=5;
inline Phone bank_phone(unsigned bank,unsigned row) {
    constexpr std::array<std::array<Phone,8>,kPhoneBanks> banks{{
        {{Phone::AA,Phone::AE,Phone::EH,Phone::EE,Phone::IH,Phone::OO,Phone::UH,Phone::ER}},
        {{Phone::EY,Phone::AY,Phone::OW,Phone::OY,Phone::AW,Phone::MM,Phone::NN,Phone::NG}},
        {{Phone::PP,Phone::BB,Phone::TT,Phone::DD,Phone::KK,Phone::GG,Phone::CH,Phone::JH}},
        {{Phone::FF,Phone::VV,Phone::TH,Phone::DH,Phone::SS,Phone::ZZ,Phone::SH,Phone::ZH}},
        {{Phone::RR,Phone::LL,Phone::WW,Phone::YY,Phone::HH,Phone::MM,Phone::NN,Phone::NG}}
    }};
    return banks[std::min<unsigned>(kPhoneBanks-1,bank)][std::min(7u,row)];
}

class Surface {
    bool down_=false;
    std::uint32_t rng_=0x514e7a21u;
    static unsigned step_at(int x) { return std::min(15u,unsigned(std::clamp(x,0,319))*16u/320u); }
    unsigned active_index(int x) const { return unsigned(grid.edit_page)*kSteps+step_at(x); }
    void mark_used(unsigned index) {
        grid.used_steps=std::uint8_t(std::max<unsigned>(grid.used_steps,index+1u));
        grid.page_count=std::uint8_t(std::max<unsigned>(1u,(unsigned(grid.used_steps)+kSteps-1u)/kSteps));
        grid.import_outcome=ParseOutcome::Valid;
    }
    void edit_expression(int x,int y) {
        const unsigned index=active_index(x);
        auto& s=grid.step[index];
        const unsigned v=std::min(255u,unsigned(std::clamp(y,160,207)-160)*255u/47u);
        switch(c.layer) {
            case Layer::Pitch: s.pitch=std::int8_t(12-int(v)*24/255); break;
            case Layer::Duration: s.duration=std::uint8_t(255u-v); break;
            case Layer::Stress: s.stress=std::uint8_t(255u-v); break;
            case Layer::Transition: s.transition=std::uint8_t(255u-v); break;
        }
        mark_used(index);++grid.generation;
    }
public:
    Control c{};
    Grid grid=factory_grid();

    void next_page() {
        const unsigned pages=std::max<unsigned>(1u,grid.page_count);
        grid.edit_page=std::uint8_t((unsigned(grid.edit_page)+1u)%pages);
        ++c.sequence;
    }

    void mutate() {
        rng_^=rng_<<13;rng_^=rng_>>17;rng_^=rng_<<5;
        const unsigned local=(rng_>>8)&15u;
        const unsigned i=unsigned(grid.edit_page)*kSteps+local;
        auto& s=grid.step[i];
        switch((rng_>>4)&3u) {
            case 0: {
                constexpr std::array<Phone,14> p{Phone::AA,Phone::AE,Phone::EH,Phone::EE,Phone::IH,Phone::OO,Phone::UH,
                                                  Phone::MM,Phone::SS,Phone::ZZ,Phone::KK,Phone::GG,Phone::RR,Phone::LL};
                s.phone=p[(rng_>>16)%p.size()];
            } break;
            case 1: s.pitch=std::int8_t(std::clamp<int>(int(s.pitch)+int((rng_>>20)%7)-3,-12,12)); break;
            case 2: s.duration=std::uint8_t(48u+((rng_>>12)%208u)); break;
            case 3: s.transition=std::uint8_t((rng_>>9)&255u); break;
        }
        mark_used(i);++grid.generation;
    }

    void touch(bool down,int x,int y) {
        x=std::clamp(x,0,319);y=std::clamp(y,0,239);
        if (down) {
            c.panic=false;
            if (y<int(kGridBottom)) {
                const unsigned index=active_index(x);
                const unsigned row=std::min(7u,unsigned(y)*8u/kGridBottom);
                grid.step[index].phone=bank_phone(c.phone_bank,row);
                grid.step[index].stress=std::max<std::uint8_t>(grid.step[index].stress,140);
                mark_used(index);++grid.generation;
            } else if (y<int(kExpressBottom)) {
                edit_expression(x,y);
            } else if (!down_) {
                const unsigned b=std::min(4u,unsigned(x)*5u/kWidth);
                if (b==0) {
                    if (y<224) c.play=!c.play;
                    else { c.play=true;++c.restart_revision; }
                } else if (b==1) {
                    if (y<224) c.loop=!c.loop;
                    else next_page();
                } else if (b==2) mutate();
                else if (b==3) {
                    if(y<224)c.layer=Layer((unsigned(c.layer)+1u)&3u);
                    else c.phone_bank=std::uint8_t((unsigned(c.phone_bank)+1u)%kPhoneBanks);
                } else { c.panic=true;c.play=false;++c.restart_revision; }
            }
        }
        down_=down;
        ++c.sequence;
    }

    void cancel(){down_=false;c.panic=true;c.play=false;++c.restart_revision;++c.sequence;}
};

class Engine {
    FormantVoice voice_;
    unsigned index_=0;
    std::uint32_t remaining_=0,total_=1;
    Phone previous_=Phone::SIL;
    std::uint32_t generation_=0;
    std::uint32_t last_restart_revision_=0;
    bool last_control_play_=false;
    std::atomic<std::uint32_t> playhead_{0};
    std::atomic<std::uint32_t> state_{std::uint32_t(PlaybackState::Stopped)};
    std::uint32_t quantum_remaining_=0;
    VoiceControl quantum_control_{};
    static float semitone(float base,int semis){return base*std::pow(2.0f,float(semis)/12.0f);}
    static std::uint32_t step_samples(const Step& s,const Control& c) {
        const unsigned ms=60u+unsigned(s.duration)*400u/255u;
        const unsigned tempo=std::clamp<unsigned>(c.tempo,40u,220u);
        return std::max(1u, (ms*kRate*100u)/(1000u*tempo));
    }
    PlaybackState state_value() const {
        return PlaybackState(state_.load(std::memory_order_acquire));
    }
    void set_state(PlaybackState state) {
        state_.store(std::uint32_t(state),std::memory_order_release);
    }
    void clear_transport(bool reset_voice) {
        if(reset_voice)voice_.reset();
        index_=0;remaining_=0;total_=1;previous_=Phone::SIL;quantum_remaining_=0;quantum_control_={};
        playhead_.store(0,std::memory_order_release);
    }
public:
    void reset(){
        voice_.reset();clear_transport(false);generation_=0;last_restart_revision_=0;last_control_play_=false;
        set_state(PlaybackState::Stopped);
    }
    std::uint32_t snapshot() const {return voice_.snapshot();}
    unsigned playhead() const {return playhead_.load(std::memory_order_acquire)&63u;}
    PlaybackState playback_state() const {return state_value();}

    void render(const Control& c,const Grid& grid,std::int16_t* out,std::size_t n) {
        if (!out) return;
        if (c.panic) {
            clear_transport(true);generation_=grid.generation;last_restart_revision_=c.restart_revision;last_control_play_=false;
            set_state(PlaybackState::Cancelled);std::fill(out,out+n,std::int16_t(0));return;
        }

        if(c.restart_revision!=last_restart_revision_) {
            last_restart_revision_=c.restart_revision;
            if(c.play) {
                clear_transport(true);generation_=grid.generation;set_state(PlaybackState::Restarted);
            }
        }

        const auto prior=state_value();
        if (!c.play) {
            if(prior!=PlaybackState::Completed&&prior!=PlaybackState::Cancelled&&prior!=PlaybackState::Stopped)
                set_state(PlaybackState::Paused);
            last_control_play_=false;
            std::fill(out,out+n,std::int16_t(0));
            return;
        }

        if(!last_control_play_) {
            if(prior==PlaybackState::Completed||prior==PlaybackState::Cancelled||prior==PlaybackState::Stopped) {
                clear_transport(true);generation_=grid.generation;set_state(PlaybackState::Restarted);
            } else if(prior==PlaybackState::Paused) {
                set_state(c.loop?PlaybackState::Looping:PlaybackState::Playing);
            }
        }
        last_control_play_=true;

        if(grid.used_steps==0) {
            clear_transport(true);generation_=grid.generation;set_state(PlaybackState::Stopped);
            std::fill(out,out+n,std::int16_t(0));return;
        }
        if (generation_!=grid.generation && remaining_==0) {
            generation_=grid.generation;
            if(index_>=grid.used_steps)index_=0;
        }

        std::size_t done=0;
        while(done<n) {
            if (remaining_==0) {
                if (index_>=grid.used_steps) {
                    if(c.loop) { index_=0;set_state(PlaybackState::Looping); }
                    else {
                        voice_.reset();previous_=Phone::SIL;quantum_remaining_=0;quantum_control_={};
                        set_state(PlaybackState::Completed);
                        std::fill(out+done,out+n,std::int16_t(0));return;
                    }
                }
                const auto& step=grid.step[index_];
                total_=remaining_=step_samples(step,c);
                playhead_.store(index_,std::memory_order_release);
                ++index_;
                if(state_value()!=PlaybackState::Restarted)set_state(c.loop?PlaybackState::Looping:PlaybackState::Playing);
            }
            const unsigned current=index_-1u;
            const auto& step=grid.step[current];
            if (quantum_remaining_==0) {
                const auto& d=phone_def(step.phone);
                const auto& pd=phone_def(previous_);
                const float progress=1.0f-float(remaining_)/float(std::max(1u,total_));
                const float transition_window=std::max(0.02f,float(step.transition)/255.0f);
                const float t=std::clamp(progress/transition_window,0.0f,1.0f);
                quantum_control_={};
                quantum_control_.phone=step.phone;
                quantum_control_.pitch_hz=semitone(float(c.base_pitch_hz),step.pitch);
                quantum_control_.effort=std::clamp(0.25f+float(step.stress)/300.0f,0.0f,1.0f);
                quantum_control_.breath=phone_def(step.phone).noise*0.15f;
                quantum_control_.gate=step.phone!=Phone::SIL;
                quantum_control_.panic=false;
                quantum_control_.direct_f1=pd.f1+(d.f1-pd.f1)*t;
                quantum_control_.direct_f2=pd.f2+(d.f2-pd.f2)*t;
                quantum_remaining_=std::min<std::uint32_t>(32u,remaining_);
            }
            const std::size_t chunk=std::min<std::size_t>({n-done,std::size_t(remaining_),std::size_t(quantum_remaining_)});
            voice_.render(quantum_control_,out+done,chunk);
            remaining_-=std::uint32_t(chunk);quantum_remaining_-=std::uint32_t(chunk);done+=chunk;
            if(remaining_==0){previous_=step.phone;quantum_remaining_=0;}
        }
    }
};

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
            const unsigned absolute=unsigned(grid.edit_page)*kSteps+col;
            const auto& s=grid.step[absolute];
            const bool active=(playhead/kSteps)==grid.edit_page&&(playhead%kSteps)==col&&c.play&&!c.panic;
            const bool edge=(x==0)||((x-1)*16u/kWidth!=col)||y==row0||y+1==row1;
            const Phone cellPhone=s.phone;
            const bool matching=bank_phone(c.phone_bank,r)==cellPhone;
            const auto ink=phone_def(cellPhone).colour;
            dst[x]=edge?0x0000:(matching?dim565(ink,active?8:5):dim565(ink,active?3:1));
        }
        const unsigned amp=(voice_snapshot>>20)&255u;
        if((playhead/kSteps)==grid.edit_page && (playhead%kSteps)<16 && y<10u+amp*kGridBottom/255u){
            const unsigned x0=(playhead%kSteps)*20u;
            for(unsigned x=x0+8;x<std::min(320u,x0+12u);++x)dst[x]=0xffff;
        }
    } else if(y<kExpressBottom){
        const auto ink=layer_colour(c.layer);
        for(unsigned col=0;col<kSteps;++col){
            const unsigned x0=col*20u,x1=x0+19u;
            const unsigned yy=express_y(grid.step[unsigned(grid.edit_page)*kSteps+col],c.layer);
            if(std::abs(int(y)-int(yy))<=2)for(unsigned x=x0+2;x<x1-1;++x)dst[x]=ink;
            if(y==160||y==207)for(unsigned x=x0;x<=x1;++x)dst[x]=0x2104;
        }
    } else {
        for(unsigned x=0;x<kWidth;++x){
            const unsigned b=std::min(4u,x*5u/kWidth);
            const bool sel=(b==0&&c.play)||(b==1&&c.loop)||(b==3);
            const std::uint16_t ink=b==4?std::uint16_t(0xf800):(b==2?std::uint16_t(0xfd20):(b==3?layer_colour(c.layer):std::uint16_t(0xbdd7)));
            const bool edge=(x==0)||((x-1)*5u/kWidth!=b)||y==kExpressBottom||y==kHeight-1;
            dst[x]=edge?0x0000:dim565(ink,(b==3||sel)?7:2);
            if(b==1&&y>=226&&y<232) {
                const unsigned local=x-(kWidth/5u);
                const unsigned page=std::min(2u,local*3u/(kWidth/5u));
                if(page<grid.page_count)dst[x]=page==grid.edit_page?0xffff:0x7bef;
            }
            if(b==3&&y>=226&&y<232) {
                const unsigned x0=3u*kWidth/5u;
                const unsigned local=x-x0;
                const unsigned bank=std::min<unsigned>(kPhoneBanks-1,local*kPhoneBanks/(kWidth/5u));
                dst[x]=bank==c.phone_bank?0xffff:0x39e7;
            }
        }
    }
}

} // namespace phonogrid
