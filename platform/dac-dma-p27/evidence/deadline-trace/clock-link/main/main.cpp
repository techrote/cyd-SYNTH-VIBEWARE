#include "probe.hpp"
#include <esp_attr.h>
#include <esp_timer.h>
#include <new>
#include <type_traits>
namespace cyd_dma::evidence {
static_assert(std::is_trivially_destructible_v<Recorder>);
extern "C" {
alignas(Recorder) DRAM_ATTR unsigned char cyd_clock_storage[sizeof(Recorder)]{};
}
static Recorder* active = nullptr;
static Bracket bracket(std::int64_t before, std::int64_t after) noexcept {
    if (before < 0 || after < before) return {0, false};
    return {std::uint64_t(after) - std::uint64_t(before), true};
}
extern "C" Bracket cyd_clock_empty() noexcept {
    const auto before = esp_timer_get_time();
    return bracket(before, esp_timer_get_time());
}
extern "C" Recorder* cyd_clock_begin(std::uint64_t epoch, std::uint32_t planned) noexcept {
    active = ::new (cyd_clock_storage) Recorder(epoch, planned);
    return active;
}
extern "C" RecordBracket cyd_clock_record(std::uint32_t seq, std::uint64_t start,
                                           std::uint64_t finish) noexcept {
    if (!active) return {{0, false}, Recorder::Result::rejected};
    const auto before = esp_timer_get_time();
    if (before < 0) { active = nullptr; return {{0, false}, Recorder::Result::rejected}; }
    const auto result = active->record(seq, start, finish);
    const auto timing = bracket(before, esp_timer_get_time());
    // A failed after-read cannot undo a record. Revoke further probe access;
    // the caller must discard the entire capture, including its Recorder*.
    if (!timing.valid) active = nullptr;
    return {timing, result};
}
}
extern "C" void app_main() {} // link-only; no timer calls or recorder construction
