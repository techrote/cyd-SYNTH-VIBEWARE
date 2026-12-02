# P27 cooperative runtime experiment — 2 December 2026 [Draft/HOLD]

Immutable parent #48 88da593621eb0411a12b2979160246f60b8530d6 (actual target build 46808208663, QA081/083). This is a new running-window scheduling candidate, not a change to the independently admitted lifecycle, nor a board adapter or authorization to activate hardware.

## Implementation

`Cooperative` is an allocation-free C++17 single-owner scheduling primitive. Each step refills audio with a bounded number of attempts, services due ordinary touch, refills between raster and transfer, then transfers at most one eight-row strip. A rendered but deferred strip is retained; no second raster or buffer reuse while pending. Transfer must be synchronous with respect to buffer ownership (completion, not merely enqueue). Frame snapshots are adapter-owned. It measures per-operation duration/call counts/overruns, queue samples and completed frames; an observed overrun or operation failure latches the scheduler. It does not autonomously recover, arm, mute, release isolation, perform electrical actions, or replace the existing supervisor.

Conservative admission is operation + next producer + guard strictly below queued blocks × 5333 us. This intentionally floors the 128/24000 sample period. The guard must cover measurement/dispatch/scheduling overhead, asynchronous EOF progress between observation and invocation, and other relevant jitter. Caller owns bounded acquisition deadlines and lease polling independently of this scheduler. A pressure/overrun/fault must never be interpreted as a valid touch observation; no deferred safety input may authorize continued output. If urgent input cannot be serviced within its deadline the separate existing isolation/cancellation contract must act. Non-running/priming/ready/draining handling is external; this prototype does not modify FreshIntent or worker shutdown. Counters are task-owned diagnostic observations, not ISR counts, WCET, or an underrun detector.

## Executed evidence

Linux x86_64 GCC 14.2.0 -O2 and Clang 17.0.0 -O1 ASan/UBSan. Exact staged Session and actual Grimoire core/panel/touch/strip Git blobs reconstructed locally and verified before execution. No SDK, board or target code was run.

- Model: 128 phase offsets, 100 frames each, 237120 simulated EOFs, maximum modeled frame duration 297840 third-microsecond ticks (99.28 ms). Assumed costs: DSP 1000 us, touch 500 us, raster 1500 us, strip transfer 1076 us, additional admission guard 500 us (not measured time). Same historical Diviner-derived transfer assumption as d58546f1. Oversized transfer deferred, pending strip retained without duplicate rendering; injected producer/raster budget overruns latch, touch cancellation prevents transfer, transfer failure latches, empty reserve and invalid producer budget refuse work.
- Actual pinned software: 16 phases × eight frames, 2371 running EOFs checked (303488 DAC codes), 262301 non-midpoint codes, 128 full RGB565 frames checked against independent row projection, every produced PCM sample compared against single-sample synthesis; real touch moves and cancellation, eight neutral drain callbacks, callback close. The fixture directly uses the real Session and Grimoire classes, not the staged translation unit/SDK bridge. Touch acquisition, SPI transfer and EOF timing remain simulated.
- Measured host operation maxima from these runs, nanoseconds: GCC DSP+queue 55171, panel 297019, touch dispatch 160; Clang sanitizer DSP+queue 1847951, panel 227306, touch dispatch 381. These are noisy host observations, exclude hardware transfer/acquisition, and are not used as scheduling bounds. No claim of target FPS, deadline closure or real electrical behavior.

## Reproduction

Use the exact prepared stage from the existing cumulative-link/prepare.py at #48 (do not mutate that stage). From this directory, set STAGE to its absolute path:

```sh
set -eu
m="$STAGE/project/main"
test "$(git hash-object "$m/dma_session.hpp")" = fa1390dfa5193eba576d7c285acc27d25d129b6a
test "$(git hash-object "$m/consumer/core.hpp")" = 795adf3691a93badda0371e4c4f7b07d64b5ef7f
test "$(git hash-object "$m/consumer/strip.hpp")" = 504f71f4948ad62c320e171ee5952f560224bb0a
test "$(git hash-object "$m/consumer/touch.hpp")" = b4cecd86d4691b0a9fe8c785e011b5033e0cf001
test "$(git hash-object "$m/consumer/panel.hpp")" = 0c36fdd78f9c857e3c0d02e782d099dc42f6bc78
for src in test.cpp instrument_test.cpp; do
  g++ -std=c++17 -O2 -Wall -Wextra -Werror -I"$m" -I"$m/consumer" "$src" -o /tmp/p27-coop-gcc
  /tmp/p27-coop-gcc
  clang++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -I"$m" -I"$m/consumer" "$src" -o /tmp/p27-coop-clang
  /tmp/p27-coop-clang
done
```

Next: independent QA of the scheduling logic and actual-core fixture, then compose the same primitive with exact staged TU hooks (fresh-intent/lease/supervisor retained), include clock/trace and bounded adapter operations in one inert ESP32 compile/link successor. All eleven cache review edges remain open; measured target timing, stack/heap, electrical isolation and physical acceptance remain HOLD. No flash or release.
