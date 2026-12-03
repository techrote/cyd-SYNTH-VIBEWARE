# QA084 — combined checkpoint-loss delivery and cooperative scheduler — 2026-12-02

Claim #7 comment 7338678063. QA base 5fb6ecbf0e6e09762a72e80fc9334eeb54d3bde2. #49 frozen c9c50cb07b3d62304b30e1e68efccd4f9b79c43c; #51 exact 28cb5f3645fc3ca0e4b70b4749342498a8938e90, tree 61c23e22a5bb4e6b5cf5c7046bdf823fa534833b. Compare: two commits ahead, three runtime paths and two workflows only. Donor 9d3efec06f94216dbdb1c7e035450addf411e1c6 and combined/extracted blob identities match: checkpoint_udp.cpp ad6840d782f54442255a4cd515034003a0436ba8; firmware/src/checkpoint_main.cpp b2c6f7dd6bee922650b93b7ccf3e262408e37da0; reaction_view.hpp fc2274ae148e59f3a3b2690f25c0d6941a693b67.

## Combined #51 independent qualification

Both exact hosted campaigns completed success: native 46833261388 (4/4 jobs: Linux, Windows, sanitizers, cross-platform gallery), target 46833261386 (2/2 panel builds). Actual downloaded ZIP bytes match published digests:
- 15580223898 b16486d1ce5b8142240187a813bbd85fa7a1f4081bbdfd6b55fecfc4e1a34a3c (Windows)
- 15580902687 83c8c337ca10f5580c080fae10b190eb72198ffdc18050f541db18d50cea6d09 (Linux gallery)
- 15580887685 da6f07a01ae032ce9693ec32a8dc49b762cfc3dd77c3df89331d2429c54705e6 (ordinary panel)
- 15581380590 07e34cd5d2219549321306f7cf0f39861580312a3738656c1ddb8af29824b82f (digital panel).

Inner Windows ZIP SHA256 9358cd50ee5825d341b1012f90f991b48a75b722ae0002c02c990669ebda05a2. All 62 payload hashes (normalize Windows separators) and 23 PE x64 headers verified. Extracted native-source.zip (101 tracked files) git subtree a30e2ed9e0bc36a93644448a6c7765101e0364da matches published exact pin; P14 source clock_sink.hpp blob 0cc9887b6325cf79b414d5ef026c4c20946bfbf8 matches b7ad6410eca359603195634059cb2e9b2cabc4ec. Linux gallery all nine payload hashes verified, all nine files byte-identical to Windows. No independent audio regeneration repeated; no audition claim. Windows extracted replay receipt pins #51 and five tests, author execution only.

Independent fresh GCC 14.2 Release build from nested source extracted into path containing spaces. Commands from extracted source root:
    cmake -S cluster -B build -DCMAKE_BUILD_TYPE=Release -DCLUSTER_CLOCK_SINK_INCLUDE="$PWD/platform/dac-lifecycle"
    cmake --build build -j4 --target cluster_checkpoint cluster_checkpoint_udp cluster_reaction_producer cluster_desktop_waveout_test cluster_link_rejoin
    ctest --test-dir build --output-on-failure -R '^(cluster_checkpoint|cluster_checkpoint_udp|cluster_reaction_producer|cluster_desktop_waveout|cluster_link_rejoin)$'
All five PASS (19.41 s CTest); all four real UDP loopback modes last_seq=80; both faults and paced-faults loss=1 rejoin=1 catchup_during_loss=1. Checkpoint explicit-loss policy, producer, modeled desktop exit/mute and reconnect passed. 160 loss/rejoin cycles, exact completion/output accounting. Initial configure omitted optional P14 include; target absent, corrected configuration before test execution. No source edits. No new CI.

Both target archives source commit/tree/cluster receipts match #51. Map hash verified (ELF/BIN intentionally not distributed, not independently hashed). Static DRAM data+bss+noinit reconciles exactly: ordinary 24956+65944+0=90900 B, digital 24972+68040+0=93012 B. Build logs confirm application flash 829201 and 833205 B of 3145728 respectively. Resource values match QA082 donor. Scope: independent combined Linux execution PASS; author Windows and target PASS; independent Windows/target re-execution NOT RUN; physical and release HOLD. 23 unchanged target profiles inherit predecessor scope only. Recommend frozen scoped combined acceptance, no merge.

## PLATFORM cooperative scheduling

Exact 6194b2491bbfb04a32982dee5e0eca1f63b3d356, one commit/four added files atop #48 88da593621eb0411a12b2979160246f60b8530d6. Reconstructed exact cooperative.hpp blob 8e40fce102153653e3b16d6c5b2bc3293c36a485. Independent modeled adapter fixture qa084_cooperative.cpp blob ef2555b3c89bc36fd8a8449ce16991db876fb5f0. Execute with g++ and clang++:
    $CC -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie -I/path/to/cooperative-runtime qualification/qa084_cooperative.cpp -o /tmp/qa084
    /tmp/qa084
Both PASS, no sanitizer findings: strict admission at transfer cost 19831 vs 19832 us (4*5333, producer 1000, guard 500), UINT_MAX overflow avoidance, retained strip under repeated pressure, cancel drops pending strip, invalid/empty queue handling, overrun latch, 3 frame wraps. Modeled adapter only. Arithmetic is conditional on queued() counting future refill blocks, a proven conservative guard including asynchronous EOF and dispatch jitter, and successful transfer meaning buffer completion. Caller must independently service acquisition deadline, lease, cancellation/isolation even under perpetual pressure or a latched fault; do not interpret pressure as touch success. Adapter must invalidate/restart stale partial frame across lifecycle boundaries even if scheduler does not observe inactive; prove actual staged TU integration separately. Scoped logic witness PASS, no actual Grimoire/Session independent reconstruction this run, no admission to physical operation; retain all 11 cache review edges. Next independently reproduce actual-core fixture, review HYBRID086 scheduling and staged integration. Speech DC correction and private cumulative audition original-byte transfer outstanding. No release, flash, merge or automation changes.
