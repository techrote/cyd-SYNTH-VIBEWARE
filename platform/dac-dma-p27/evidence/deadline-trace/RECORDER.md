# Bounded single-worker service recorder — Draft/HOLD (1 Dec 2026)

Parent a9b37bbfc67108e23393a921f06b4291c3484178; frozen #33 b56e6b320e34bfed6df4917c14b197fa6b8ba013 and #17 unchanged. Pure C++17 diagnostic fixture; no target hooks, SDK changes, physical output, firmware or safety claims.

The scheduler must independently establish a fixed epoch and planned service sequence. One serial task supplies start/finish timestamps from the same extended monotonic floor-microsecond clock. The recorder stores a bounded prefix (default 256 rows, 12 bytes each) and counts later valid records that cannot fit; no overwriting, retry, allocation, I/O, or clock query in record(). Invalid plan, sequence, interval, or count makes the capture unexportable. Seal exactly once with explicitly observed underruns from a separate defined counter, then quiesce the writer before reading/exporting. Never call from ISR or concurrently access it. No automatic synthesis of missing records, and no underrun inference. At 128 frames/24 kHz, 256 consecutive records cover about 1.365 seconds; longer captures require a deliberately selected larger capacity and measured target resource budget, or a different independently reviewed streaming design. Default footprint measured 3112 bytes on this host only, not an ESP32 placement or timing result.

Reproduce in this directory:

    g++ -std=c++17 -Wall -Wextra -Werror -O2 recorder_test.cpp -o recorder-gcc
    ./recorder-gcc > gcc.jsonl
    clang++ -std=c++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer recorder_test.cpp -o recorder-clang
    ./recorder-clang > clang.jsonl
    cmp gcc.jsonl clang.jsonl
    node recorder_roundtrip.mjs gcc.jsonl
    node recorder_roundtrip.mjs clang.jsonl

Actual author execution: GCC 14.2.0 and Clang 17.0.0 ASan/UBSan, each 100043 checks PASS; 100000 record attempts, 256 retained, 99744 capacity drops; four synthetic JSON traces byte-identical, SHA256 a607ac2dee12b928781378a0371f40ac04bfae957829fffc23e676b3bcaf65e4. Node v22.16.0 exact inherited analyze.mjs blob 9807f384afde79c228e1224769ce24b0a6f45837; both 4/4 roundtrip suites PASS. Fixture identity hashes intentionally synthetic. No target timing measured.

Next: independent QA review, then separately stage target link-only clock/placement witness with actual SDK and reviewed overhead controls; do not enable in app_main, instrument ISR, or claim DMA/physical deadlines. Actual measured combined target workload, SDK bounded shutdown and all cache edges remain open. Existing alternate-entry capture-chain QA still pending.
