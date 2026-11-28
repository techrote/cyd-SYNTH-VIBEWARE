#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace ttsart {

constexpr unsigned kRate = 24000;
constexpr unsigned kBlock = 128;
constexpr unsigned kWidth = 320;
constexpr unsigned kHeight = 240;
constexpr float kTau = 6.2831853071795864769f;

enum class Phone : std::uint8_t {
    SIL, AA, AE, EE, IH, OO, UH, MM, NN, FF, SS, SH, TT, KK, RR, HH, COUNT
};

struct PhoneDef {
    const char* name;
    float f1, f2, f3;
    float bandwidth;
    float voiced;
    float noise;
    std::uint16_t colour;
};

inline constexpr std::array<PhoneDef, static_cast<unsigned>(Phone::COUNT)> kPhones{{
    {"_",    400, 1400, 2400, 120, 0.00f, 0.00f, 0x2104},
    {"AA",   760, 1150, 2500, 105, 1.00f, 0.02f, 0xfca8},
    {"AE",   660, 1700, 2450, 100, 1.00f, 0.02f, 0xfb06},
    {"EE",   300, 2350, 3000,  90, 1.00f, 0.01f, 0x9fe7},
    {"IH",   430, 2000, 2850,  95, 1.00f, 0.02f, 0x6fdc},
    {"OO",   330,  900, 2250,  95, 1.00f, 0.01f, 0x667f},
    {"UH",   520, 1200, 2400, 110, 1.00f, 0.02f, 0x8d9b},
    {"MM",   260, 1000, 2100, 135, 0.75f, 0.05f, 0xbdf7},
    {"NN",   300, 1450, 2350, 130, 0.72f, 0.06f, 0xa55f},
    {"FF",   500, 1800, 3100, 180, 0.00f, 0.90f, 0xefe0},
    {"SS",  1000, 3000, 4700, 220, 0.00f, 1.00f, 0xff80},
    {"SH",   650, 2200, 3400, 200, 0.00f, 0.92f, 0xfdc0},
    {"TT",   700, 2600, 3900, 170, 0.08f, 0.78f, 0xf986},
    {"KK",   550, 1700, 3300, 190, 0.08f, 0.82f, 0xd99f},
    {"RR",   450, 1500, 2300, 110, 0.92f, 0.08f, 0xd5ff},
    {"HH",   700, 1600, 2700, 240, 0.00f, 0.75f, 0xc638}
}};

inline const PhoneDef& phone_def(Phone p) {
    auto i = static_cast<unsigned>(p);
    return kPhones[std::min<unsigned>(i, unsigned(kPhones.size() - 1))];
}

struct Token {
    Phone phone = Phone::SIL;
    std::uint16_t ms = 120;
    std::int8_t pitch = 0;
    std::uint8_t stress = 128;
};

struct Phrase {
    std::array<Token, 48> token{};
    std::uint8_t count = 0;
};

inline bool is_vowel(char c) {
    return c=='a'||c=='e'||c=='i'||c=='o'||c=='u'||c=='y';
}

inline Phone vowel_phone(char c) {
    switch(c) {
        case 'a': return Phone::AE;
        case 'e': return Phone::EE;
        case 'i': return Phone::IH;
        case 'o': return Phone::OO;
        case 'u': return Phone::UH;
        case 'y': return Phone::EE;
        default: return Phone::AA;
    }
}

inline Phone consonant_phone(char c) {
    switch(c) {
        case 'm': case 'b': case 'p': return Phone::MM;
        case 'n': case 'd': return Phone::NN;
        case 'f': case 'v': return Phone::FF;
        case 's': case 'z': case 'c': case 'x': return Phone::SS;
        case 't': case 'j': return Phone::TT;
        case 'k': case 'g': case 'q': return Phone::KK;
        case 'r': case 'l': case 'w': return Phone::RR;
        case 'h': return Phone::HH;
        default: return Phone::SIL;
    }
}

inline char lower_ascii(char c) {
    return c >= 'A' && c <= 'Z' ? char(c + ('a' - 'A')) : c;
}

inline Phrase parse_text(const char* text) {
    Phrase out{};
    if (!text) return out;
    unsigned word_index = 0;
    for (std::size_t i = 0; text[i] && out.count < out.token.size(); ++i) {
        char c = lower_ascii(text[i]);
        if (c == ' ' || c == '\t' || c == '-' || c == '/') {
            if (out.count && out.token[out.count-1].phone != Phone::SIL) {
                out.token[out.count++] = {Phone::SIL, 70, 0, 0};
            }
            ++word_index;
            continue;
        }
        Phone p = Phone::SIL;
        if (c == 's' && lower_ascii(text[i+1]) == 'h') {
            p = Phone::SH; ++i;
        } else if (c == 't' && lower_ascii(text[i+1]) == 'h') {
            p = Phone::TT; ++i;
        } else if (is_vowel(c)) {
            p = vowel_phone(c);
        } else {
            p = consonant_phone(c);
        }
        if (p == Phone::SIL) continue;
        const bool vowel = is_vowel(c);
        const std::uint16_t dur = vowel ? 145 : 82;
        const std::int8_t contour = std::int8_t((int(word_index % 5) - 2) * 2);
        const std::uint8_t stress = std::uint8_t(vowel ? 185 : 118);
        out.token[out.count++] = {p, dur, contour, stress};
    }
    if (out.count == 0) out.token[out.count++] = {Phone::AA, 180, 0, 160};
    return out;
}

template <typename T>
class Exchange {
    static_assert(std::atomic<std::uint32_t>::is_always_lock_free, "32-bit atomics required");
    static_assert(std::is_trivially_copyable<T>::value, "snapshot type must be trivially copyable");
    static constexpr std::size_t kWords = (sizeof(T) + sizeof(std::uint32_t) - 1) / sizeof(std::uint32_t);
    std::array<std::atomic<std::uint32_t>, kWords> word_{};
    std::atomic<std::uint32_t> sequence_{0};
public:
    Exchange() {
        for (auto& w: word_) w.store(0u,std::memory_order_relaxed);
    }
    // Single control/UI writer. Payload words are atomic so a racing reader
    // never performs a C++ data race. Odd sequence means publication active.
    void publish(const T& value) {
        std::array<std::uint32_t,kWords> local{};
        std::memcpy(local.data(),&value,sizeof(T));
        const auto odd=sequence_.fetch_add(1u,std::memory_order_seq_cst)+1u;
        for(std::size_t i=0;i<kWords;++i)word_[i].store(local[i],std::memory_order_seq_cst);
        sequence_.store(odd+1u,std::memory_order_seq_cst);
    }
    // Single audio reader. Accept only a complete even sequence seen before
    // and after the atomic payload copy; otherwise retry without blocking.
    bool read(T& out, std::uint32_t* generation = nullptr) const {
        std::array<std::uint32_t,kWords> local{};
        for(unsigned tries=0;tries<16;++tries){
            const auto a=sequence_.load(std::memory_order_seq_cst);
            if(a&1u)continue;
            for(std::size_t i=0;i<kWords;++i)local[i]=word_[i].load(std::memory_order_seq_cst);
            const auto b=sequence_.load(std::memory_order_seq_cst);
            if(a==b && !(b&1u)){
                std::copy_n(reinterpret_cast<const unsigned char*>(local.data()),sizeof(T),reinterpret_cast<unsigned char*>(&out));
                if(generation)*generation=b>>1;
                return true;
            }
        }
        return false;
    }
};

struct VoiceControl {
    Phone phone = Phone::AA;
    float morph = 0.0f;
    float pitch_hz = 150.0f;
    float effort = 0.65f;
    float breath = 0.05f;
    float direct_f1 = 0.0f;
    float direct_f2 = 0.0f;
    bool gate = false;
    bool panic = true;
};

class Resonator {
    float a1_ = 0.0f, a2_ = 0.0f, gain_ = 1.0f;
    float y1_ = 0.0f, y2_ = 0.0f;
public:
    void configure(float hz, float bandwidth, float gain) {
        hz = std::clamp(hz, 80.0f, float(kRate) * 0.45f);
        bandwidth = std::clamp(bandwidth, 40.0f, 800.0f);
        const float r = std::exp(-3.14159265358979323846f * bandwidth / float(kRate));
        a1_ = 2.0f * r * std::cos(kTau * hz / float(kRate));
        a2_ = -(r * r);
        gain_ = gain * (1.0f - r);
    }
    float tick(float x) {
        const float y = gain_ * x + a1_ * y1_ + a2_ * y2_;
        y2_ = y1_; y1_ = y;
        return y;
    }
    void reset() { y1_ = y2_ = 0.0f; }
};

class FormantVoice {
    Resonator f1_, f2_, f3_;
    std::uint32_t phase_ = 0;
    std::uint32_t noise_ = 0x9e3779b9u;
    float env_ = 0.0f;
    float hp_in_ = 0.0f, hp_out_ = 0.0f;
    std::atomic<std::uint32_t> snapshot_{0};
    static std::uint32_t phase_step(float hz) {
        return std::uint32_t(std::clamp(hz, 30.0f, 1400.0f) * (4294967296.0 / double(kRate)));
    }
    float white() {
        noise_ ^= noise_ << 13; noise_ ^= noise_ >> 17; noise_ ^= noise_ << 5;
        return (float((noise_ >> 8) & 0xffffu) / 32767.5f) - 1.0f;
    }
public:
    void reset() {
        phase_ = 0; env_ = hp_in_ = hp_out_ = 0.0f;
        f1_.reset(); f2_.reset(); f3_.reset();
        snapshot_.store(0, std::memory_order_release);
    }

    std::uint32_t snapshot() const {
        return snapshot_.load(std::memory_order_acquire);
    }

    void render(const VoiceControl& c, std::int16_t* out, std::size_t n) {
        if (!out) return;
        if (c.panic) {
            reset();
            std::fill(out, out+n, std::int16_t(0));
            return;
        }
        const auto& d = phone_def(c.phone);
        float f1 = c.direct_f1 > 0.0f ? c.direct_f1 : d.f1;
        float f2 = c.direct_f2 > 0.0f ? c.direct_f2 : d.f2;
        const float f3 = d.f3;
        const float bw = d.bandwidth + 120.0f * std::clamp(c.breath, 0.0f, 1.0f);
        f1_.configure(f1, bw, 1.20f);
        f2_.configure(f2, bw * 1.1f, 0.72f);
        f3_.configure(f3, bw * 1.35f, 0.42f);
        const float effort = std::clamp(c.effort, 0.0f, 1.0f);
        const float breath = std::clamp(c.breath + d.noise * 0.75f, 0.0f, 1.0f);
        const float voiced = d.voiced * (1.0f - 0.45f * breath);
        const auto step = phase_step(c.pitch_hz);
        float peak = 0.0f;
        for (std::size_t i=0; i<n; ++i) {
            if (c.gate) env_ = std::min(1.0f, env_ + 1.0f / 120.0f);
            else env_ = std::max(0.0f, env_ - 1.0f / 240.0f);

            phase_ += step;
            const float p = float(phase_ >> 16) * (1.0f / 65535.0f);
            const float glottal = (1.0f - 2.0f * p) * (0.72f + 0.28f * std::sin(kTau * p));
            const float turbulent = white();
            float source = (glottal * voiced + turbulent * breath) * env_ * (0.20f + 0.80f * effort);
            float y = f1_.tick(source) + f2_.tick(source) + f3_.tick(source);
            const float hp = y - hp_in_ + 0.992f * hp_out_;
            hp_in_ = y; hp_out_ = hp;
            const float scaled = std::clamp(hp * 9000.0f, -12000.0f, 12000.0f);
            out[i] = std::int16_t(scaled);
            peak = std::max(peak, std::abs(scaled));
        }
        const auto pf1 = std::uint32_t(std::clamp(f1 / 8.0f, 0.0f, 1023.0f));
        const auto pf2 = std::uint32_t(std::clamp(f2 / 8.0f, 0.0f, 1023.0f));
        const auto amp = std::uint32_t(std::clamp(peak / 48.0f, 0.0f, 255.0f));
        snapshot_.store(pf1 | (pf2 << 10) | (amp << 20), std::memory_order_release);
    }
};

inline void write_wav_header(std::uint8_t* h, std::uint32_t samples) {
    const std::uint32_t data = samples * 2u;
    std::memcpy(h, "RIFF", 4);
    const std::uint32_t riff = 36u + data;
    std::memcpy(h+4, &riff, 4);
    std::memcpy(h+8, "WAVEfmt ", 8);
    const std::uint32_t fmt_size = 16;
    const std::uint16_t pcm = 1, channels = 1, bits = 16;
    const std::uint32_t rate = kRate, byte_rate = kRate * 2u;
    const std::uint16_t align = 2;
    std::memcpy(h+16, &fmt_size, 4);
    std::memcpy(h+20, &pcm, 2);
    std::memcpy(h+22, &channels, 2);
    std::memcpy(h+24, &rate, 4);
    std::memcpy(h+28, &byte_rate, 4);
    std::memcpy(h+32, &align, 2);
    std::memcpy(h+34, &bits, 2);
    std::memcpy(h+36, "data", 4);
    std::memcpy(h+40, &data, 4);
}

inline std::uint16_t dim565(std::uint16_t c, unsigned num, unsigned den=8) {
    const unsigned r = ((c >> 11) & 31u) * num / den;
    const unsigned g = ((c >> 5) & 63u) * num / den;
    const unsigned b = (c & 31u) * num / den;
    return std::uint16_t((r << 11) | (g << 5) | b);
}

} // namespace ttsart
