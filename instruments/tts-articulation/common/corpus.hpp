#pragma once
#include <array>
#include <cstdint>

namespace ttsart {

enum class CorpusMode : std::uint8_t { Text, Phonemes };

struct CorpusItem {
    const char* id;
    const char* category;
    CorpusMode mode;
    const char* payload;
};

inline constexpr std::array<CorpusItem,17> kCommonFirstWaveCorpus{{
    {"hello-world","ordinary",CorpusMode::Text,"Hello world."},
    {"machine-voice","ordinary",CorpusMode::Text,"The machine has found its voice."},
    {"seashells","consonant-contrast",CorpusMode::Text,"She sells seashells by the seashore."},
    {"pangram","broad-coverage",CorpusMode::Text,"The quick brown fox jumps over the lazy dog."},
    {"signal-statement","intonation",CorpusMode::Text,"The signal is ready."},
    {"signal-question","intonation",CorpusMode::Text,"Is the signal ready?"},
    {"count-one-ten","numbers",CorpusMode::Text,"Count from one to ten: one, two, three, four, five, six, seven, eight, nine, ten."},
    {"word-music","musical-language",CorpusMode::Text,"The word becomes music."},
    {"vowel-words","vowel-contrast",CorpusMode::Text,"Beat bit bet bat bot bought book boot bird bait bite boat boy bout."},
    {"consonant-words","consonant-contrast",CorpusMode::Text,"Pat bat, tan Dan, coat goat, fan van, sip zip, thin then, ship vision, chin gin."},
    {"punctuation","punctuation",CorpusMode::Text,"Ready, steady, speak; pause. Are we ready? Yes!"},
    {"long-phrase","long-form",CorpusMode::Text,"A small offline speech instrument should remain responsive while it receives commands, changes voice settings, survives stream transitions, and continues to produce bounded deterministic audio without relying on a network connection."},
    {"phoneme-vowels","explicit-phonemes",CorpusMode::Phonemes,"IY1 IH1 EH1 AE1 AA1 AO1 UH1 UW1 ER1 EY1 AY1 OW1 OY1 AW1"},
    {"phoneme-consonants","explicit-phonemes",CorpusMode::Phonemes,"P B T D K G F V TH DH S Z SH ZH CH JH M N NG L R W Y HH"},
    {"phoneme-diphthongs","diphthongs",CorpusMode::Phonemes,"EY1 AY1 OW1 OY1 AW1 PAU EY2 AY2 OW2 OY2 AW2"},
    {"pitched-vowels-high","musical-vocalisation",CorpusMode::Phonemes,"AA1 IY2 OW1 UW2 AE1 ER2"},
    {"pitched-vowels-low","musical-vocalisation",CorpusMode::Phonemes,"UW2 AO1 AA2 ER1 IY2"}
}};

} // namespace ttsart
