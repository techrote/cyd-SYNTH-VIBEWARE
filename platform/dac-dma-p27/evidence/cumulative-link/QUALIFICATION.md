# Cumulative P27 qualification route — Draft/HOLD (1 December 2026)

Source batch remains exactly 83c6e3d6b2116f3106bcb09c64a82e146e9bf74a. This qualification-only successor adds no runtime changes. Independent QA must admit the batch and this runner before the target-link mode or hosted target job is used. No installed SDK mutation except the explicitly disposable checkout in link mode. No flash, target execution, owner electrical readiness or firmware redistribution.

The earlier target-link and acquisition-loss C++ tests were written for the frozen staging translation unit and the one-argument worker_stop API. run_stage.py verifies their original Git blobs, the actual new staged TU and all staged consumer and mock headers. It generates a temporary test against the cumulative main.cpp, preserving the original musical, fresh-intent, loss-of-acquisition and panic cases; updates terminal stop to the real request/poll/worker path; probes late callback buffer preservation and terminal refusal; and compares actual staging RGB565 strips, including adjacent canaries, with the direct pinned Grimoire raster during a live musical gesture. The host fixture is serialized, and does not establish target display transfer, scheduling, frame rate or deadline compliance.

Use the previously qualified espressif/idf:v5.4.2 disposable container and exact SDK f5c3654a1c2d2a01f7f67def7a0dc48e691f63c0, Grimoire 68e0d8606dd20099e1e4d3fef950182ae60f1b9d and QA054 header from 2a6126b1b387f8093444b0a86b42d02e61d9e3fd (path in README.md). As in frozen #33, configure Git safe.directory for the three known checkout roots in the disposable container if needed. Use a fresh outside work directory:

    bash qualify_target.sh --prepare-only "$IDF_PATH" "$CONSUMER_CHECKOUT" "$QA054_HEADER" /tmp/p27-prepared

After independent source/runner admission and on a fresh disposable SDK checkout:

    bash qualify_target.sh --link-after-independent-qa "$IDF_PATH" "$CONSUMER_CHECKOUT" "$QA054_HEADER" /tmp/p27-link

These commands are not dispatches or acceptance. Only publish work/receipts, never staged SDK source, ELF, firmware or build directory. Missing Clang is explicitly recorded; complete the full two-compiler host gate in the authorized environment with run_stage.py and run_host.py before claiming that evidence. A successful target command is a link/static screen result only, not cache closure, target runtime, audio safety, board readiness or release acceptance. Preserve unresolved indirect edges and independently inspect the callback gate's target atomic code, session placement, app_main, and neutral ring initialization.

Executed this invocation: Python bytecode syntax check, synthetic adapter shape/frame insertion and wrong-blob rejection, shell syntax/invalid-mode refusal; connector read of exact inherited tests confirmed unique include/entry/frame insertion and two stop call sites each. Actual staged TU execution and full preparation NOT RUN; actual SDK target compile/link NOT RUN. Prior source batch host receipts unchanged. Exact locally checked run_stage.py blob 24a8e7db0e614225e3ce90567c267c96d9a645e1; qualify_target.sh blob 511d7b4276cd1f24eba524b8359bff07c939688f.

Next: independent QA admission, one scoped hosted job using the existing P27 SDK container route, full prepare and native staging regressions followed by compile/link and nonfirmware receipts. No duplicate CI or modification of frozen #33/#17. Physical HOLD.
