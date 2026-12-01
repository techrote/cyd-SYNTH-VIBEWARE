#pragma once
#include "recorder.hpp"
namespace cyd_dma::evidence {
using Recorder = ServiceRecorder<>;
struct Bracket { std::uint64_t elapsed_us; bool valid; };
struct RecordBracket { Bracket clock; Recorder::Result result; };
// Single serial task only. No hardware peripheral is initialized here.
extern "C" Bracket cyd_clock_empty() noexcept;
extern "C" Recorder* cyd_clock_begin(std::uint64_t epoch, std::uint32_t planned) noexcept;
extern "C" RecordBracket cyd_clock_record(std::uint32_t seq, std::uint64_t start,
                                           std::uint64_t finish) noexcept;
}
