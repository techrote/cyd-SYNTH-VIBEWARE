#pragma once
#include "../common/speech.hpp"
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>

namespace vocalis {
using namespace ttsart;

constexpr unsigned kFieldBottom = 168;
constexpr unsigned kPhoneTop = 168;
constexpr unsigned kPhoneBottom = 208;

struct Control {
    std::uint16_t x = 160;
    std::uint16_t y = 88;
    std::uint16_t pitch_hz = 150;
    std::uint8_t effort = 170;
    std::uint8_t breath = 24;
    Phone phone = Phone::AA;
    bool gate = false;
    bool autoplay = false;
    bool phrase_loop = true;
    bool panic = true;
    bool recording = false;
    bool gesture_playback = false;
    std::uint32_t sequence = 0;
};

struct GesturePoint {
    std::uint16_t x = 160;
    std::uint16_t y = 88;
    std::uint16_t pitch_hz = 150;
    std::uint8_t effort = 170;
};

class Surface {
    std::array<GesturePoint,128> gesture_{};
    unsigned gesture_count_ = 0;
    unsigned gesture_index_ = 0;
    std::uint32_t last_capture_ms_ = 0;
    bool down_ = false;
    bool field_down_ = false;
    bool pitch_drag_ = false;
    bool effort_drag_ = false;
    static Phone ribbon_phone(unsigned x) {
        constexpr std::array<Phone,8> p{
            Phone::AA, Phone::EE, Phone::OO, Phone::MM,
            Phone::FF, Phone::SS, Phone::RR, Phone::HH
        };
        return p[std::min(7u, x * 8u / kWidth)];
    }
    void apply_field(int x, int y) {
        if (x < 24) {
            pitch_drag_ = true;
            const float t = 1.0f - float(std::clamp(y,0,int(kFieldBottom-1))) / float(kFieldBottom-1);
            c.pitch_hz = std::uint16_t(80.0f + t * 320.0f);
            return;
        }
        if (x >= 296) {
            effort_drag_ = true;
            const float t = 1.0f - float(std::clamp(y,0,int(kFieldBottom-1))) / float(kFieldBottom-1);
            c.effort = std::uint8_t(35.0f + t * 220.0f);
            return;
        }
        c.x = std::uint16_t(std::clamp(x,24,295));
        c.y = std::uint16_t(std::clamp(y,0,int(kFieldBottom-1)));
        field_down_ = true;
        c.gate = !c.panic;
        c.autoplay = false;
        c.gesture_playback = false;
    }
public:
    Control c{};

    unsigned gesture_count() const { return gesture_count_; }

    void touch(bool down, int x, int y) {
        x = std::clamp(x,0,319);
        y = std::clamp(y,0,239);
        if (down && !down_) {
            c.panic = false;
            pitch_drag_ = effort_drag_ = field_down_ = false;
            if (y < int(kFieldBottom)) {
                apply_field(x,y);
                if (c.recording && gesture_count_ == 0) {
                    gesture_[gesture_count_++] = {c.x,c.y,c.pitch_hz,c.effort};
                }
            } else if (y < int(kPhoneBottom)) {
                c.phone = ribbon_phone(unsigned(x));
                c.autoplay = false;
                c.gesture_playback = false;
                c.gate = false;
            } else {
                const unsigned b = std::min(4u, unsigned(x) * 5u / kWidth);
                if (b == 0) {
                    c.autoplay = !c.autoplay;
                    c.gesture_playback = false;
                    c.gate = c.autoplay;
                } else if (b == 1) {
                    c.recording = !c.recording;
                    c.gesture_playback = false;
                    if (c.recording) {
                        gesture_count_ = gesture_index_ = 0;
                        last_capture_ms_ = 0;
                    }
                } else if (b == 2) {
                    if (gesture_count_ >= 2) {
                        c.gesture_playback = !c.gesture_playback;
                        c.autoplay = false;
                        gesture_index_ = 0;
                        c.gate = c.gesture_playback;
                    }
                } else if (b == 3) {
                    c.breath = c.breath < 80 ? 180 : 24;
                } else {
                    c.panic = true;
                    c.gate = false;
                    c.autoplay = false;
                    c.gesture_playback = false;
                }
            }
        } else if (down && y < int(kFieldBottom)) {
            if (pitch_drag_ || x < 24) apply_field(std::min(x,23),y);
            else if (effort_drag_ || x >= 296) apply_field(std::max(x,296),y);
            else apply_field(x,y);
        }
        if (!down && down_) {
            if (field_down_ && !c.gesture_playback && !c.autoplay) c.gate = false;
            pitch_drag_ = effort_drag_ = field_down_ = false;
        }
        down_ = down;
        ++c.sequence;
    }

    void tick(std::uint32_t now_ms) {
        if (c.recording && down_ && field_down_) {
            if (gesture_count_ < gesture_.size() &&
                (last_capture_ms_ == 0 || std::uint32_t(now_ms-last_capture_ms_) >= 20u)) {
                gesture_[gesture_count_++] = {c.x,c.y,c.pitch_hz,c.effort};
                last_capture_ms_ = now_ms;
            }
        }
        if (c.gesture_playback && gesture_count_ >= 2) {
            if (last_capture_ms_ == 0 || std::uint32_t(now_ms-last_capture_ms_) >= 20u) {
                const auto& p = gesture_[gesture_index_];
                c.x=p.x;c.y=p.y;c.pitch_hz=p.pitch_hz;c.effort=p.effort;
                c.gate = !c.panic;
                gesture_index_ = (gesture_index_ + 1u) % gesture_count_;
                last_capture_ms_ = now_ms;
                ++c.sequence;
            }
        }
    }

    void cancel() {
        down_=field_down_=pitch_drag_=effort_drag_=false;
        c.gate=false;c.autoplay=false;c.gesture_playback=false;c.recording=false;c.panic=true;
        ++c.sequence;
    }
};

class Engine {
    FormantVoice voice_;
    unsigned phrase_index_ = 0;
    std::uint32_t phrase_remaining_ = 0;
    std::uint32_t last_sequence_ = 0;
    Phone previous_phone_ = Phone::AA;
    static float direct_f1(const Control& c) {
        const float aperture = 1.0f - float(std::min<unsigned>(c.y,kFieldBottom-1)) / float(kFieldBottom-1);
        return 280.0f + (1.0f-aperture) * 620.0f;
    }
    static float direct_f2(const Control& c) {
        const float front = float(std::clamp<int>(int(c.x),24,295)-24) / 271.0f;
        return 800.0f + front * 1900.0f;
    }
    static float semitone(float base, int semis) {
        return base * std::pow(2.0f, float(semis)/12.0f);
    }
public:
    void reset() {
        voice_.reset();phrase_index_=0;phrase_remaining_=0;last_sequence_=0;previous_phone_=Phone::AA;
    }

    std::uint32_t snapshot() const { return voice_.snapshot(); }

    void render(const Control& c, const Phrase& phrase, std::int16_t* out, std::size_t n) {
        if (c.panic) {
            voice_.render({Phone::SIL,0,150,0,0,0,0,false,true},out,n);
            phrase_index_=0;phrase_remaining_=0;
            return;
        }
        if (!c.autoplay) {
            VoiceControl v{};
            v.phone=c.phone;
            v.pitch_hz=float(c.pitch_hz);
            v.effort=float(c.effort)/255.0f;
            v.breath=float(c.breath)/255.0f;
            v.gate=c.gate;
            v.panic=false;
            if (c.phone==Phone::AA || c.phone==Phone::AE || c.phone==Phone::EE ||
                c.phone==Phone::IH || c.phone==Phone::OO || c.phone==Phone::UH) {
                v.direct_f1=direct_f1(c);
                v.direct_f2=direct_f2(c);
            }
            voice_.render(v,out,n);
            phrase_index_=0;phrase_remaining_=0;
            last_sequence_=c.sequence;
            return;
        }

        std::size_t done=0;
        while (done<n) {
            if (phrase.count==0) {
                std::fill(out+done,out+n,std::int16_t(0));
                return;
            }
            if (phrase_remaining_==0) {
                if (phrase_index_>=phrase.count) {
                    if (c.phrase_loop) phrase_index_=0;
                    else {
                        std::fill(out+done,out+n,std::int16_t(0));
                        return;
                    }
                }
                const auto& t=phrase.token[phrase_index_];
                phrase_remaining_=std::max<std::uint32_t>(1u, std::uint32_t(t.ms)*kRate/1000u);
                previous_phone_=t.phone;
                ++phrase_index_;
            }
            const auto& t=phrase.token[(phrase_index_+phrase.count-1u)%phrase.count];
            const std::size_t chunk=std::min<std::size_t>(n-done,phrase_remaining_);
            VoiceControl v{};
            v.phone=t.phone;
            v.pitch_hz=semitone(float(c.pitch_hz),t.pitch);
            v.effort=std::clamp(float(c.effort)/255.0f*(0.55f+float(t.stress)/360.0f),0.0f,1.0f);
            v.breath=float(c.breath)/255.0f;
            v.gate=t.phone!=Phone::SIL;
            v.panic=false;
            voice_.render(v,out+done,chunk);
            phrase_remaining_-=std::uint32_t(chunk);
            done+=chunk;
        }
        last_sequence_=c.sequence;
    }
};

inline void row(const Control& c, std::uint32_t voice_snapshot, unsigned y, std::uint16_t* dst) {
    if (!dst || y>=kHeight) return;
    const auto& pd = phone_def(c.phone);
    for (unsigned x=0;x<kWidth;++x) dst[x]=0x0842;

    if (y < kFieldBottom) {
        for (unsigned x=0;x<kWidth;++x) {
            if (x<24 || x>=296) dst[x]=0x1084;
            else if (x%34==0 || y%28==0) dst[x]=0x10a5;
        }
        const unsigned py = unsigned((400-std::clamp<unsigned>(c.pitch_hz,80,400))* (kFieldBottom-1) / 320u);
        if (std::abs(int(y)-int(py))<=2) for(unsigned x=2;x<22;++x) dst[x]=0xffff;
        const unsigned ey = unsigned((255u-c.effort)*(kFieldBottom-1)/255u);
        if (std::abs(int(y)-int(ey))<=2) for(unsigned x=298;x<318;++x) dst[x]=0xffff;

        const int cx=int(c.x), cy=88;
        const int aperture=12 + int(c.y)*38/int(kFieldBottom-1);
        const int rx=72;
        const int dy=std::abs(int(y)-cy);
        if (dy<=aperture) {
            const float q=1.0f-float(dy*dy)/float(std::max(1,aperture*aperture));
            const int half=int(float(rx)*std::sqrt(std::max(0.0f,q)));
            for(int x=std::max(24,cx-half);x<=std::min(295,cx+half);++x) {
                const bool lip = (std::abs(x-(cx-half))<3 || std::abs(x-(cx+half))<3 ||
                                  dy>=aperture-2);
                dst[x]=lip?pd.colour:0x1803;
            }
        }
        const int tongue_y=112 + int(c.y)/5;
        if (std::abs(int(y)-tongue_y)<=3)
            for(int x=std::max(25,int(c.x)-18);x<=std::min(294,int(c.x)+18);++x) dst[x]=0xfca8;

        const unsigned f1=(voice_snapshot&1023u)*8u;
        const unsigned f2=((voice_snapshot>>10)&1023u)*8u;
        const unsigned amp=(voice_snapshot>>20)&255u;
        if (y>=4 && y<16) {
            const unsigned a=std::min(255u,amp);
            for(unsigned x=36;x<36+a;++x) if(x<292) dst[x]=0x7bef;
        }
        if (y>=20 && y<25) {
            unsigned x=24+std::min(270u,f1*270u/3200u); if(x<296) dst[x]=0xffff;
        }
        if (y>=28 && y<33) {
            unsigned x=24+std::min(270u,f2*270u/3200u); if(x<296) dst[x]=0xffe0;
        }
    } else if (y < kPhoneBottom) {
        constexpr std::array<Phone,8> phones{
            Phone::AA,Phone::EE,Phone::OO,Phone::MM,Phone::FF,Phone::SS,Phone::RR,Phone::HH
        };
        for (unsigned x=0;x<kWidth;++x) {
            const unsigned b=std::min(7u,x*8u/kWidth);
            const bool sel=phones[b]==c.phone;
            const bool edge=(x==0)||((x-1)*8u/kWidth != b);
            dst[x]=edge?0x0000:dim565(phone_def(phones[b]).colour,sel?7:2);
        }
    } else {
        for (unsigned x=0;x<kWidth;++x) {
            const unsigned b=std::min(4u,x*5u/kWidth);
            const bool sel=(b==0&&c.autoplay)||(b==1&&c.recording)||(b==2&&c.gesture_playback)||
                           (b==3&&c.breath>=80)||(b==4&&c.panic);
            const std::uint16_t ink=b==4?0xf800:(b==3?0x07ff:0xbdd7);
            const bool edge=(x==0)||((x-1)*5u/kWidth != b)||y==kPhoneBottom||y==kHeight-1;
            dst[x]=edge?0x0000:dim565(ink,sel?7:2);
        }
    }
}

} // namespace vocalis
