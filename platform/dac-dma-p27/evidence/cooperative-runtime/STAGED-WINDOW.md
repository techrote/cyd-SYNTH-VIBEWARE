# Cooperative staged running window — 2026-12-02

Draft/HOLD successor of 6194b2491bbfb04a32982dee5e0eca1f63b3d356; #48 88da593621eb0411a12b2979160246f60b8530d6 remains immutable. QA084 (#2 comment 7338747514) independently qualified the modeled predecessor scheduler subject to acquisition/lease cancellation and generation invalidation; this is author implementation evidence, not independent acceptance.

## Functionality
- Running-window deadlines start at successful arm, including before first invocation; pressure and late or failed acquisition cannot extend validity. Check time before/after work and lease polling; deny renewal until a valid observation. Latch terminal faults/overruns.
- Invalidate partial display strip on generation change even when no inactive invocation is observed. Preserve current/previous scheduler metrics.
- Bind existing staged PCM, touch, rows, invalid intent and lease hooks; retain fixed 5120-byte RGB565 strip and synchronous completion contract. Reject invalid or late input before dispatch. No autonomous rearm, electrical action or board activation.
- Preserve exact cooperative.hpp and original cumulative stage. Append an inert, retained cooperative step, not a new app_main.

## Executed author host qualification
Linux x86-64 GCC 14.2.0 and Clang 17.0.0. Reconstructed actual cumulative staged TU and nine headers, three SDK mocks, exact pinned blob identity checks. Real Grimoire core, panel, strip, touch, callback-closed Session/IdfBridge, FreshIntent, LeaseMonitor and QA054 ShutdownSupervisor execute; SDK callbacks, time/EOF schedule, input and synchronous transfer are simulated. The real DSP/raster execute but the modeled clock does not measure CPU time.

From this directory with exact prepared (or exact host-reconstructed) stage and mock root:
```sh
python3 run_window.py host "$STAGE" ../../mock g++
python3 run_window.py host "$STAGE" ../../mock clang++
```
Use an absolute mock root if invoking from elsewhere. Both compilers: C++17, O1, ASan/UBSan, warnings as errors, no sanitize recovery; ESP_PLATFORM for TU fixture. Model witness PASS and all nine actual-TU modes PASS: music, flush, pressure, late, lease, denied, transfer, panic, panic-denied. Music/flush each three complete RGB565 frames compared against actual frame-local reference, 92/94 strips, 2195/2270 non-neutral DAC codes, 20 modeled renewals each. Old-generation rearm refused, fresh rearm restarts row zero; cancellation drains eight EOFs neutral, pressure cancels without acquisition/transfer, late no-contact rejected, expired 20-ms lease refuses renewal despite later progress, terminal faults latch; supervised shutdown and late-callback ring preservation checked. Corrupt staged main.cpp rejected before composition.

## Target gate
```sh
python3 run_window.py target-stage "$STAGE" "$FRESH_OUTPUT"
```
Requires full exact prepared stage/SDK overlay, creates a separate stage and manifest with retained symbol; full target-stage route and new ESP32 compile/link NOT RUN. Local ESP-IDF/Xtensa absent. Independent QA admission required before one scoped hosted campaign with original IRAM/assert/cache gates retained. All eleven transitive cache edges, physical isolation and actual target resource/deadline measurements remain open. No target activation, merge, release or flash. Prior #48 target PASS does not qualify this successor.
