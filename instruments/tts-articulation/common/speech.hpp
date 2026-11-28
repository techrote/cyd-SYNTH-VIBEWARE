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
    SIL, AA, AE, EH, EE, IH, OO, UH, ER, EY, AY, OW, OY, AW,
    MM, NN, NG, PP, BB, TT, DD, KK, GG, FF, VV, TH, DH, SS, ZZ, SH, ZH, CH, JH,
    RR, LL, WW, YY, HH, COUNT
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
    {"EH",   530, 1850, 2500, 100, 1.00f, 0.02f, 0xfcc8},
    {"EE",   300, 2350, 3000,  90, 1.00f, 0.01f, 0x9fe7},
    {"IH",   430, 2000, 2850,  95, 1.00f, 0.02f, 0x6fdc},
    {"OO",   330,  900, 2250,  95, 1.00f, 0.01f, 0x667f},
    {"UH",   520, 1200, 2400, 110, 1.00f, 0.02f, 0x8d9b},
    {"ER",   490, 1350, 1700, 110, 0.96f, 0.03f, 0xad7f},
    {"EY",   520, 1900, 2600, 100, 1.00f, 0.02f, 0xbfe8},
    {"AY",   680, 1500, 2550, 105, 1.00f, 0.02f, 0xfd4a},
    {"OW",   500, 1050, 2350, 105, 1.00f, 0.02f, 0x75ff},
    {"OY",   470, 1250, 2450, 105, 1.00f, 0.02f, 0x86df},
    {"AW",   700, 1250, 2500, 110, 1.00f, 0.03f, 0xf54a},
    {"MM",   260, 1000, 2100, 135, 0.75f, 0.05f, 0xbdf7},
    {"NN",   300, 1450, 2350, 130, 0.72f, 0.06f, 0xa55f},
    {"NG",   300, 1150, 2300, 140, 0.70f, 0.08f, 0x9d5f},
    {"PP",   650, 1900, 3300, 190, 0.00f, 0.72f, 0xfaa0},
    {"BB",   650, 1900, 3300, 185, 0.48f, 0.45f, 0xfb60},
    {"TT",   700, 2600, 3900, 170, 0.00f, 0.78f, 0xf986},
    {"DD",   700, 2500, 3800, 165, 0.50f, 0.44f, 0xfa46},
    {"KK",   550, 1700, 3300, 190, 0.00f, 0.82f, 0xd99f},
    {"GG",   550, 1650, 3200, 185, 0.52f, 0.46f, 0xda5f},
    {"FF",   500, 1800, 3100, 180, 0.00f, 0.90f, 0xefe0},
    {"VV",   500, 1800, 3100, 175, 0.58f, 0.58f, 0xd7e0},
    {"TH",   620, 2350, 3600, 205, 0.00f, 0.86f, 0xeec8},
    {"DH",   620, 2300, 3500, 195, 0.52f, 0.55f, 0xd6c8},
    {"SS",  1000, 3000, 4700, 220, 0.00f, 1.00f, 0xff80},
    {"ZZ",   950, 2900, 4500, 210, 0.55f, 0.62f, 0xfec0},
    {"SH",   650, 2200, 3400, 200, 0.00f, 0.92f, 0xfdc0},
    {"ZH",   650, 2150, 3350, 195, 0.50f, 0.60f, 0xe5c0},
    {"CH",   720, 2400, 3600, 190, 0.00f, 0.88f, 0xfc8c},
    {"JH",   720, 2350, 3500, 185, 0.46f, 0.58f, 0xe4ec},
    {"RR",   450, 1500, 2300, 110, 0.92f, 0.08f, 0xd5ff},
    {"LL",   400, 1350, 2600, 120, 0.86f, 0.08f, 0xb67f},
    {"WW",   330,  850, 2200, 125, 0.88f, 0.05f, 0x6dbf},
    {"YY",   300, 2200, 2900, 110, 0.88f, 0.04f, 0x9fdf},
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

enum class ParseOutcome : std::uint8_t {
    Valid,
    Empty,
    UnsupportedCharacters,
    UnsupportedLanguage,
    InvalidPhonetic,
    Truncated,
    AcceptedPartial
};

struct ParseResult {
    Phrase phrase{};
    ParseOutcome outcome = ParseOutcome::Empty;
    std::uint8_t unsupported = 0;
    bool partial = false;
};

inline const char* parse_outcome_name(ParseOutcome outcome) {
    switch (outcome) {
        case ParseOutcome::Valid: return "valid";
        case ParseOutcome::Empty: return "empty";
        case ParseOutcome::UnsupportedCharacters: return "unsupported-characters";
        case ParseOutcome::UnsupportedLanguage: return "unsupported-language";
        case ParseOutcome::InvalidPhonetic: return "invalid-phonetic";
        case ParseOutcome::Truncated: return "truncated";
        case ParseOutcome::AcceptedPartial: return "accepted-partial";
    }
    return "unknown";
}

inline bool is_vowel(char c) {
    return c=='a'||c=='e'||c=='i'||c=='o'||c=='u'||c=='y';
}

inline bool is_vowel_phone(Phone p) {
    switch (p) {
        case Phone::AA: case Phone::AE: case Phone::EH: case Phone::EE:
        case Phone::IH: case Phone::OO: case Phone::UH: case Phone::ER:
        case Phone::EY: case Phone::AY: case Phone::OW: case Phone::OY: case Phone::AW:
            return true;
        default: return false;
    }
}

inline Phone vowel_phone(char c) {
    switch(c) {
        case 'a': return Phone::AE;
        case 'e': return Phone::EH;
        case 'i': return Phone::IH;
        case 'o': return Phone::OO;
        case 'u': return Phone::UH;
        case 'y': return Phone::EE;
        default: return Phone::AA;
    }
}

inline Phone consonant_phone(char c) {
    switch(c) {
        case 'm': return Phone::MM;
        case 'n': return Phone::NN;
        case 'p': return Phone::PP;
        case 'b': return Phone::BB;
        case 't': return Phone::TT;
        case 'd': return Phone::DD;
        case 'k': case 'q': case 'c': return Phone::KK;
        case 'g': return Phone::GG;
        case 'f': return Phone::FF;
        case 'v': return Phone::VV;
        case 's': return Phone::SS;
        case 'z': return Phone::ZZ;
        case 'j': return Phone::JH;
        case 'r': return Phone::RR;
        case 'l': return Phone::LL;
        case 'w': return Phone::WW;
        case 'y': return Phone::YY;
        case 'h': return Phone::HH;
        default: return Phone::SIL;
    }
}

inline char lower_ascii(char c) {
    return c >= 'A' && c <= 'Z' ? char(c + ('a' - 'A')) : c;
}

inline bool append_token(ParseResult& out, Phone phone, std::uint16_t ms,
                         std::int8_t pitch, std::uint8_t stress) {
    if (out.phrase.count >= out.phrase.token.size()) return false;
    out.phrase.token[out.phrase.count++] = {phone, ms, pitch, stress};
    return true;
}

inline ParseResult parse_text_detailed(const char* text, bool allow_partial=false) {
    ParseResult out{};
    if (!text || !*text) return out;
    bool saw_input=false, unsupported=false, foreign=false, truncated=false;
    unsigned word_index=0;
    auto append_phone=[&](Phone p, bool vowel) {
        const std::uint16_t dur = vowel ? 145 : 82;
        const std::int8_t contour = std::int8_t((int(word_index % 5) - 2) * 2);
        const std::uint8_t stress = std::uint8_t(vowel ? 185 : 118);
        if (!append_token(out,p,dur,contour,stress)) truncated=true;
    };
    auto append_pause=[&]() {
        if (out.phrase.count && out.phrase.token[out.phrase.count-1].phone!=Phone::SIL &&
            !append_token(out,Phone::SIL,70,0,0)) truncated=true;
    };

    for (std::size_t i=0;text[i];++i) {
        const auto uc=static_cast<unsigned char>(text[i]);
        if (uc>=0x80u) { saw_input=true;foreign=true;continue; }
        const char c=lower_ascii(text[i]);
        if (c==' '||c=='\t'||c=='\r'||c=='\n'||c=='-'||c=='/'||c=='\''||
            c=='.'||c==','||c=='!'||c=='?'||c==';'||c==':') {
            append_pause();
            if (c==' '||c=='\t'||c=='\r'||c=='\n'||c=='-'||c=='/') ++word_index;
            continue;
        }
        if (c<'a'||c>'z') { saw_input=true;unsupported=true;continue; }
        saw_input=true;
        const char next=lower_ascii(text[i+1]);
        Phone p=Phone::SIL;
        bool vowel=false;
        if (c=='s'&&next=='h') { p=Phone::SH;++i; }
        else if (c=='z'&&next=='h') { p=Phone::ZH;++i; }
        else if (c=='c'&&next=='h') { p=Phone::CH;++i; }
        else if (c=='t'&&next=='h') { p=Phone::TH;++i; }
        else if (c=='p'&&next=='h') { p=Phone::FF;++i; }
        else if (c=='n'&&next=='g') { p=Phone::NG;++i; }
        else if (c=='e'&&next=='e') { p=Phone::EE;vowel=true;++i; }
        else if (c=='o'&&next=='o') { p=Phone::OO;vowel=true;++i; }
        else if (c=='e'&&next=='y') { p=Phone::EY;vowel=true;++i; }
        else if (c=='a'&&(next=='i'||next=='y')) { p=Phone::AY;vowel=true;++i; }
        else if (c=='o'&&(next=='w'||next=='u')) { p=Phone::OW;vowel=true;++i; }
        else if (c=='o'&&(next=='i'||next=='y')) { p=Phone::OY;vowel=true;++i; }
        else if (c=='a'&&(next=='u'||next=='w')) { p=Phone::AW;vowel=true;++i; }
        else if (c=='e'&&next=='r') { p=Phone::ER;vowel=true;++i; }
        else if (c=='x') {
            append_phone(Phone::KK,false);
            append_phone(Phone::SS,false);
            continue;
        } else if (is_vowel(c)) { p=vowel_phone(c);vowel=true; }
        else p=consonant_phone(c);
        if (p!=Phone::SIL) append_phone(p,vowel||is_vowel_phone(p));
        else unsupported=true;
    }

    while (out.phrase.count && out.phrase.token[out.phrase.count-1].phone==Phone::SIL) --out.phrase.count;
    if (!out.phrase.count) {
        if (!saw_input) out.outcome=ParseOutcome::Empty;
        else if (foreign) out.outcome=ParseOutcome::UnsupportedLanguage;
        else if (unsupported) out.outcome=ParseOutcome::UnsupportedCharacters;
        else out.outcome=ParseOutcome::Empty;
        return out;
    }
    if (truncated) { out.outcome=ParseOutcome::Truncated;out.partial=true;return out; }
    if (foreign||unsupported) {
        out.unsupported=std::uint8_t(std::min<unsigned>(255u,unsigned(foreign)+unsigned(unsupported)));
        if (allow_partial) { out.outcome=ParseOutcome::AcceptedPartial;out.partial=true;return out; }
        out.phrase.count=0;
        out.outcome=foreign?ParseOutcome::UnsupportedLanguage:ParseOutcome::UnsupportedCharacters;
        return out;
    }
    out.outcome=ParseOutcome::Valid;
    return out;
}

inline bool phone_name_equal(const char* begin, std::size_t n, const char* name) {
    std::size_t i=0;
    for (;i<n&&name[i];++i) if (lower_ascii(begin[i])!=lower_ascii(name[i])) return false;
    return i==n && name[i]=='\0';
}

inline Phone phonetic_phone(const char* begin, std::size_t n) {
    while(n && begin[n-1]>='0' && begin[n-1]<='2') --n;
    for (unsigned p=0;p<unsigned(Phone::COUNT);++p)
        if (phone_name_equal(begin,n,kPhones[p].name)) return Phone(p);
    struct Alias { const char* name; Phone phone; };
    static constexpr Alias aliases[]{
        {"PAU",Phone::SIL},{"IY",Phone::EE},{"UW",Phone::OO},{"AO",Phone::AA},
        {"P",Phone::PP},{"B",Phone::BB},{"T",Phone::TT},{"D",Phone::DD},
        {"K",Phone::KK},{"G",Phone::GG},{"F",Phone::FF},{"V",Phone::VV},
        {"S",Phone::SS},{"Z",Phone::ZZ},{"M",Phone::MM},{"N",Phone::NN},
        {"L",Phone::LL},{"R",Phone::RR},{"W",Phone::WW},{"Y",Phone::YY}
    };
    for(const auto& alias:aliases)
        if(phone_name_equal(begin,n,alias.name))return alias.phone;
    return Phone::COUNT;
}

inline ParseResult parse_phonetic_detailed(const char* text, bool allow_partial=false) {
    ParseResult out{};
    if (!text || !*text) return out;
    bool invalid=false,foreign=false,truncated=false,saw=false;
    for (std::size_t i=0;text[i];) {
        while (text[i]==' '||text[i]=='\t'||text[i]=='\r'||text[i]=='\n'||text[i]=='/') ++i;
        if (!text[i]) break;
        const std::size_t start=i;
        while (text[i]&&text[i]!=' '&&text[i]!='\t'&&text[i]!='\r'&&text[i]!='\n'&&text[i]!='/') {
            if (static_cast<unsigned char>(text[i])>=0x80u) foreign=true;
            ++i;
        }
        const std::size_t n=i-start;saw=true;
        const Phone found=foreign?Phone::COUNT:phonetic_phone(text+start,n);
        if (found==Phone::COUNT) { invalid=true;continue; }
        const bool vowel=is_vowel_phone(found);
        if (!append_token(out,found,vowel?145:82,0,vowel?185:118)) truncated=true;
    }
    if (!out.phrase.count) {
        if (!saw) out.outcome=ParseOutcome::Empty;
        else if (foreign) out.outcome=ParseOutcome::UnsupportedLanguage;
        else out.outcome=ParseOutcome::InvalidPhonetic;
        return out;
    }
    if (truncated) { out.outcome=ParseOutcome::Truncated;out.partial=true;return out; }
    if (invalid||foreign) {
        if (allow_partial) { out.outcome=ParseOutcome::AcceptedPartial;out.partial=true;return out; }
        out.phrase.count=0;
        out.outcome=foreign?ParseOutcome::UnsupportedLanguage:ParseOutcome::InvalidPhonetic;
        return out;
    }
    out.outcome=ParseOutcome::Valid;
    return out;
}

inline Phrase parse_text(const char* text) {
    return parse_text_detailed(text,true).phrase;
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
        phase_ = 0; noise_ = 0x9e3779b9u; env_ = hp_in_ = hp_out_ = 0.0f;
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
