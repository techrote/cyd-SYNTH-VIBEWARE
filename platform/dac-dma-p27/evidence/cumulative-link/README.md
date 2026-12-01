# P27 cumulative lifecycle link candidate — Draft/HOLD, 1 Dec 2026

Detached successor of dc945fe09bd30f677f5f7f6163eba4fcb8b23071. This is a coherent compile-only candidate, not an approved firmware. It retains the frozen #33 startup, allocation rollback, neutral-ring, assertion and refill-placement overlays; adds the exact previously host-tested callback admission gate, QA054 shutdown supervisor, outer disable first-error propagation and RTC deinit error propagation. The target entry points route terminal shutdown through request/poll/worker-run instead of direct bridge.stop. Ordinary Grimoire touch, PCM, strip rendering, musical mute and fresh-intent paths are unchanged. app_main remains empty. The 20 ms clock budget is a provisional software disposition budget only.

Mask-first reset ordering is deliberately excluded: it may leave live DMA unserviced during allocator contention or failure. Denied isolation and expired pending requests intentionally retain the earlier neutral-refill fallback; closing admission without confirmed independent isolation could freeze a non-neutral DMA ring. This is not quiescence; no claim that neutral refill is electrically safe. Busy close, failed shutdown, and late return retain resources. No automatic rearm, retry, delete, physical gate implementation or activation.

## Exact build-local staging

Use fresh, disposable exact SDK checkout (v5.4.2) and exact Grimoire repository checkout (68e0d8606dd20099e1e4d3fef950182ae60f1b9d). Recover QA054 shutdown_supervisor.hpp from 2a6126b1b387f8093444b0a86b42d02e61d9e3fd, path platform/dac-dma-p27/evidence/shutdown-supervisor-witness/shutdown_supervisor.hpp. Python 3.10+.

    python3 prepare.py "$IDF_PATH" "$CONSUMER_CHECKOUT" "$QA054_HEADER" /tmp/p27-cumulative
    # Only after independent review and in the disposable SDK checkout:
    cp /tmp/p27-cumulative/overlay/components/esp_driver_dac/{dac_continuous.c,dac_common.c,linker.lf} "$IDF_PATH/components/esp_driver_dac/"
    idf.py -C /tmp/p27-cumulative/project -B /tmp/p27-cumulative/build -D IDF_TARGET=esp32 build

The preparation code never changes the SDK, checks input/output Git blob identities and emits a manifest. SDK overlay files retain upstream Apache-2.0 notices; do not distribute them or firmware. Compile/link only; no flash, run or owner physical test authorization. Apply the existing frozen #33 assertion/refill-helper/IRAM screening and exact target config checks without relaxation. Retain new shutdown symbols, inspect inert app_main, callback gate atomic codegen and DRAM placement; preserve ELF hash, map, disassembly, symbols, sdkconfig, size, logs and manifest, not firmware. Include old and new cache edges; no assertion of cache safety from a green direct screen. Use matching #33 link receipt for size delta only, not runtime deadline estimates.

## Evidence and limitations

Exact upstream full driver/common/linker and original three transform files independently fetched and Git blob hashed; independently reconstructed original startup/allocation/neutral chain to exact 0221c5496a4af08cc5af3ff6d33689ac17479216, then composed outer returned-error patch to c729391d052f8892e3e959cd92d93161ceaba71e, RTC common to 567de7430375a5324039632e60bba152b479e3ae and linker to 6031cc7419d2b4a872fd1893f4f2c0bdae8c3b78. Existing host component/composition receipts remain valid at their original refs, not this new target. Python end-to-end preparation and native/target build of this candidate are NOT RUN in this invocation. Independent QA pending. No installed SDK or target execution. Remaining gates: actual compile/link and transitive atomic/cache placement, lower-level returned error + callback admission end-to-end execution, actual bounded shutdown/combined deadlines, stock-board revision and electrical isolation. Physical HOLD.

Next: independent review of pinned assembly, run prepare in isolated authorized SDK route, host compose actual SDK shutdown return paths with closed callback admission, then one inert target compile/link campaign. No changes to #33/#17.

## Cumulative native shutdown witness (same invocation, subsequent commit)

Before copying overlays into the disposable SDK, run:

    python3 run_host.py /tmp/p27-cumulative "$IDF_PATH"

The runner verifies exact staged headers and full SDK original/overlay identities, extracts exact function bodies, and compiles the actual test fixture in a fresh temporary directory. The alternative --excerpts route accepts only the exact pinned three headers, mock driver, and four SDK body fragments. That route was executed locally with GCC 14.2 and Clang 17, C++17 ASan/UBSan: 12 corrected cases PM off and 14 PM on per compiler (52 cumulative cases), plus eight negative controls reproducing hidden interrupt/RTC errors when either overlay is removed. Both SDK function bodies are present in the same process as callback-close and QA054. The test checks first error, operation order, retained registration, unchanged descriptor stand-ins during and after a modeled interrupt/RTC/PM stall, terminal quarantine and no rearm. An initial runner attempt exposed include shadowing; copying the fixture into its temporary compilation directory fixed it, and all negative controls then failed as expected. No actual target scheduling, hardware, cache behavior or electrical evidence. Full stage extraction route and actual target build not run. Existing musical parity receipt remains separate; this witness does not repeat it. Locally tested fixture blob 654afb58023ba9c01e1ddd8c4be6ff950d1fbad2 and runner blob 3ab3c399372a99716a278ab3a7304e722f7eecbb.
