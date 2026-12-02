# Cooperative deadline telemetry — 2 December 2026

Draft/HOLD successor of refill-touch donor 9328c2f806a21b71449956d4a4fb60562f277c08, independently reviewed #54 remains frozen. No new activation, permission, driver or ISR code. Single-owner stats add per-operation timed call count, saturating elapsed sum, software queue admission count/denial and minimum signed budget margin; separate visual-admission denial. Existing max/overrun/frame/queue metrics and strict admission decisions retained. No new clock reads or queue reads. A clock reversal is an overrun, excluded from timed totals. Minimum margin sentinel INT64_MAX means no valid queue-budget sample. The signed margin is a software queue model (q * 5333 us minus declared costs), NOT measured hardware DMA slack, no underrun or physical deadline claim. Refill q>depth retains original immediate fault; those invalid observations do not enter margin sampling. Visual denial is counted only after software queue admission. Current and previous generation stats remain available through RunningWindow. Native sizeof Stats 312 bytes (previous 120; additional 192 each, two generation snapshots), target size/stack overhead NOT RUN.

Actual local GCC 14.2 / Clang 17 C++17 ASan/UBSan runs passed the exact-header telemetry regression: positive/zero/negative budget margins, visual-only denial and retained strip resume, elapsed sum/max, actual over-budget operation and reversed-clock exclusion. Model clock and queue only. Source hashes matched original header db96fcf16c4eec5c6384fe6f2a8766be6d71c69f, corrected header 5ceca9381a7bd0c927a4abaae2ef9b1f3b592d15 and test dd8bb870f2ca66021c4e8e14cd402bdd24b182db.

```sh
$CXX -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie deadline_metrics_test.cpp -o /tmp/deadline-metrics
/tmp/deadline-metrics
```

Runner updated to pin new header and execute test before actual staged-TU modes. Full runner, real consumer timing, ESP32 target link and physical NOT RUN. Local git remote unavailable (could not resolve github.com); connector source read succeeded. Independent QA089 owns refill-touch review; next run integrate admitted donor and telemetry in one pinned candidate, record actual operation times using a real monotonic clock, verify target size and existing 11 cache edges, maintain isolation HOLD. Do not repeat frozen #54 campaign.
