#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace cyd_platform {
// Software-only engineering boundary. No driver, descriptor ownership, or
// physical mute guarantee. The owner must serialize all calls.
struct DmaBlock {
    static constexpr std::size_t frames=128, words=2*frames, bytes=2*words;
    static constexpr std::uint16_t neutral=0x8000;
    std::array<std::uint16_t,words> data{};
    constexpr DmaBlock() { for(auto& w:data) w=neutral; }
    static constexpr std::uint16_t encode(std::int16_t pcm) {
        return std::uint16_t(((32768+std::int32_t(pcm)/2)>>8)<<8);
    }
    void pack(const std::int16_t* pcm) {
        for(std::size_t i=0;i<frames;++i) {
            data[2*i]=data[2*i+1]=encode(pcm[i]);
        }
    }
};
struct DmaWriteResult { bool ok; std::size_t bytes; };
enum class DmaAdmissionResult { complete, inhibited, invalid, incomplete };
// One-way latch: an incomplete write or panic forbids further submissions.
// No retry, restart, or assertion of DMA drain. A separate, verified device
// lifecycle must establish physical quiescence before constructing a new owner.
class DmaAdmission {
    DmaBlock block_;
    bool inhibited_=false, attempted_=false;
public:
    DmaAdmission()=default;
    DmaAdmission(const DmaAdmission&)=delete;
    DmaAdmission& operator=(const DmaAdmission&)=delete;
    bool inhibited() const { return inhibited_; }
    bool output_may_be_pending() const { return attempted_; }
    void inhibit() { inhibited_=true; }
    template<class Writer>
    DmaAdmissionResult submit(const std::int16_t* pcm, Writer&& write) {
        if(inhibited_) return DmaAdmissionResult::inhibited;
        if(!pcm) { inhibit(); return DmaAdmissionResult::invalid; }
        block_.pack(pcm);
        attempted_=true;
        const DmaWriteResult r=write(block_.data.data(),DmaBlock::bytes);
        if(!r.ok || r.bytes!=DmaBlock::bytes) {
            inhibit(); return DmaAdmissionResult::incomplete;
        }
        return DmaAdmissionResult::complete;
    }
};
}
