# Post-refill touch scheduling — 2 December 2026

Separate Draft/HOLD corrective donor from QA087 runtime ef03bef7bd46cdd5ea3665190fbc4edf20d3c185. Frozen #54 999e606eb777d8b6f9e40eb72efca6c2d79c9d25: author target compile/link PASS, QA088 independent receipt PASS (run 46869157376, QA checkpoint #7 7344544510). No changes to that candidate.

A touch-due flag sampled before audio refill can become stale: initial acquisition at 0, nominal period 8000 us, absolute validity 10000 us. One modeled 1000-us audio refill beginning at 7500 us crosses the due threshold. Original skips touch, defers visual work and can cancel at the next invocation at 10000 us. New scheduler samples due after initial refill; audio still first, fresh touch at 8500 us, visual work resumes, no cancellation. Exact 8000-us boundary also covered. Below boundary no early scan; real expiry before or during refill still cancels. No lease, isolation, fault or generation policy changes. Existing bool API retained.

Local exact baseline blobs e44b87ed2c76e72577d155a08612545a09618505 and d862068fd92c6b0e6a487a6b9d262cb121cccb3b verified with git hash-object. New blobs db96fcf16c4eec5c6384fe6f2a8766be6d71c69f / 90420345535458684025c959ac9817e331bdd537; witness 2b1be832868bce99190c54c186ddf9f3e64bc4db. GCC and Clang C++17 ASan/UBSan, warnings as errors, all four executions passed (negative control with baseline headers, corrected headers without argument). Commands, using witness copied beside headers or include path:
```sh
$CXX -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I"$HEADER_DIR" refill_touch_test.cpp -o /tmp/refill-touch-test
/tmp/refill-touch-test # corrected; pass baseline argument with original headers
```
Updated run_window.py pins corrected headers and runs the regression before existing actual staged-TU gates. Full runner / instrument replay / new target link NOT RUN. Model clock/queue, no target measurement. All existing physical and cache gates retained. QA independently review correction and compose with future exact target successor before any target dispatch. No activation.
