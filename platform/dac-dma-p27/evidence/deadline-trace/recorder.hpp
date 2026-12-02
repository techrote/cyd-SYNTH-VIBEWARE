#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace cyd_dma::evidence {
// Diagnostic only. One serial task owns all calls; read only after seal and
// external quiescence. Not ISR-safe, a scheduler, or an output safety interlock.
template<std::size_t Capacity = 256> class ServiceRecorder {
public:
    static constexpr std::uint32_t max_blocks = 100000;
    static constexpr std::uint64_t max_us = 1000000000000ULL;
    struct Row { std::uint32_t seq, start_offset_us, finish_offset_us; };
    enum class Result { stored, dropped, rejected };
    static_assert(Capacity > 0 && Capacity <= max_blocks);
    static_assert(sizeof(Row) == 12);
    ServiceRecorder(std::uint64_t epoch, std::uint32_t planned) noexcept
        : epoch_(epoch), planned_(planned), valid_(planned > 0 && planned <= max_blocks &&
          epoch <= max_us && (std::uint64_t(planned)*16000+2)/3 <= max_us-epoch) {}
    ServiceRecorder(const ServiceRecorder&) = delete;
    ServiceRecorder& operator=(const ServiceRecorder&) = delete;
    Result record(std::uint32_t seq, std::uint64_t start, std::uint64_t finish) noexcept {
        if (!valid_ || sealed_) return Result::rejected;
        if (seq >= planned_ || (seen_ && seq <= last_seq_) || start < epoch_ ||
            finish < start || finish > max_us || finish-epoch_ > UINT32_MAX ||
            (seen_ && start-epoch_ < last_finish_)) {
            valid_ = false; // invalid capture is not exportable, even after seal
            return Result::rejected;
        }
        seen_ = true;
        last_seq_ = seq;
        last_finish_ = std::uint32_t(finish-epoch_);
        if (size_ == Capacity) { ++dropped_; return Result::dropped; }
        rows_[size_++] = Row{seq, std::uint32_t(start-epoch_), last_finish_};
        return Result::stored;
    }
    // Supply explicit observed underruns from a separately defined source.
    // Missing service records and deadline misses are NOT underrun counts.
    bool seal(std::uint32_t observed_underruns) noexcept {
        if (sealed_ || !valid_) return false;
        if (observed_underruns > max_blocks) { valid_ = false; return false; }
        underruns_ = observed_underruns;
        sealed_ = true;
        return true;
    }
    bool exportable() const noexcept { return valid_ && sealed_; }
    std::uint64_t epoch() const noexcept { return epoch_; }
    std::uint32_t planned() const noexcept { return planned_; }
    std::uint32_t size() const noexcept { return exportable() ? size_ : 0; }
    std::uint32_t dropped() const noexcept { return exportable() ? dropped_ : 0; }
    std::uint32_t underruns() const noexcept { return exportable() ? underruns_ : 0; }
    const Row* row(std::uint32_t i) const noexcept {
        return exportable() && i < size_ ? &rows_[i] : nullptr;
    }
private:
    std::array<Row, Capacity> rows_{};
    const std::uint64_t epoch_;
    const std::uint32_t planned_;
    std::uint32_t size_=0, dropped_=0, underruns_=0, last_seq_=0, last_finish_=0;
    bool valid_, seen_=false, sealed_=false;
};
} // namespace cyd_dma::evidence
