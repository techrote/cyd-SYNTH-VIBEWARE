# QA087 — actual staged cooperative runtime and visual deadline — 2 December 2026

Claim #7 7343016537. Frozen QA086 predecessor 60a2cf987d56627daa8d98d47d86c132e59b2847. QA independently authored hosted workflow commit 2a71455dac797daefd40b7858a8944bbe6b9dccd; workflow blob a490ffbd55299649483486298fa6c410b9b66059. Guarded fast-forward on #15, no author branch changes. Source custody baseline 0f8fe7419e8f1a41f631a883d7eb5d53c789a286 (tree 905c4f6b35d103c78b8e24c946a69814d831a995); finite visual-deadline successor ef03bef7bd46cdd5ea3665190fbc4edf20d3c185 (tree 1f4542353836a031d22e90b91cdae8dd0b9c1f54). Comparison exactly six files changed, one commit, no staged input changes.

## Independently executed actual staged translation units

QA-owned push workflow run https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46865059077 job 143404132492 completed SUCCESS. Direct push-run query (PR-only helper omitted it). Exact checkouts, pinned run_window.py blobs d74b47d088730bd56689ae3b94f29392a705a757 / 8fbf0b7ce5c8a8783269335d2b440b9b67212ccb. Unchanged author runner executed independently with GCC 13.3 and Clang 18.1.3 ASan/UBSan:

    cd platform/dac-dma-p27/evidence/cooperative-runtime
    python3 run_window.py host qa-host-stage qa-host-stage/mock g++
    python3 run_window.py host qa-host-stage qa-host-stage/mock clang++

All nine actual staged-TU modes (music, flush, pressure, late, lease, denied, transfer, panic, panic-denied) PASS per compiler per candidate, 36 mode executions total. Running-window model PASS four times; successor visual deadline test PASS twice. Actual Grimoire audio producer and strip raster compared by staged witness with SDK callbacks, clock, SPI and touch modeled: music frames=3 strips=92 nonneutral=2195 renewals=20; flush frames=3 strips=94 nonneutral=2270 renewals=20, identical on both exact heads and compilers. Neutral shutdown, late EOF and denied isolation exercised. Original headers + successor unchanged deadline witness independently compiled twice; both reproduced original avoidable cancellation. Negative control expected defect observed, not acceptance of original visual scheduling. No sanitizer report in actual archived logs.

Original 5727-byte evidence ZIP artifact 15595906699 downloaded, actual SHA256 60fba26006d97d7c64dfbfbc2708376166cbf95220a2aaa4f296844fcdfbe987 matches hosted digest; all 12 entries readable, four runner logs have 9 mode PASS lines each, two negative logs and identity receipts verified. Archive expires 2027-03-02. Workflow only logs and identity, no firmware.

## New independent boundary witness

Exact successor headers reconstructed locally: cooperative.hpp e44b87ed2c76e72577d155a08612545a09618505 and running_window.hpp d862068fd92c6b0e6a487a6b9d262cb121cccb3b; verified git hash-object. qualification/qa087_deadline.cpp executed blob 8e85951b5d82dca30915232552aa6dec33e584dc.

    $CXX -std=c++17 -O1 -g -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I EXACT_COOPERATIVE_DIR qualification/qa087_deadline.cpp -o witness
    ./witness

GCC 14.2 / Clang 17 each PASS 27 cases; strict -1/0/+1 us transfer and raster admission, fresh elapsed producer cost before admission, same pending strip resumed without rerasterizing, time origins zero, 10^12, and near uint64 maximum. No sanitizer reports. Model only; actual hardware scheduling not demonstrated.

## Disposition

QA086 actual-TU source-transfer execution blocker closed through standard hosted QA route. Frozen baseline actual-TU PASS, but visual deadline negative control reproduced. Successor exact ef03bef7 actual-TU and independent boundary PASS; recommend isolated compile/link only for that corrected head, within existing authority and after original target-stage pins/custody available (runner target-stage requires CMake/config and SDK overlay files not supplied by host-stage custody alone). Do not activate, flash, promote, release or claim electrical/runtime cache safety. All eleven cache edges and actual physical timing/isolation remain HOLD. Independent Windows and ESP32 re-execution NOT RUN here. Preserve #51 28cb5f3645fc3ca0e4b70b4749342498a8938e90 scoped acceptance, #53 experimental scope. Integration R2 sidecar (issue #7 comment 7342646244) author Linux headless evidence only, private original bytes needed for independent replay. Speech #36 DC blocker unchanged. Next: PLATFORM owns pinned target preparation and compile/link; QA consume exact artifacts and review unresolved edges; sidecar independent Windows replay if authorized transfer. No automation changes.
