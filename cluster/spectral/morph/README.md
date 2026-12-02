# HYBRID086 — procedural spectral morph, experimental Draft/HOLD

Original portable C++17 core, successor to the independent numerical/codec PASS of HYBRID085. No imported third-party source or new dependency. This is a distinct synthetic-source workload, not a lossless replacement for raw PCM analysis.

Four deterministic phase-modulated voices, 256 samples at a modeled 8 kHz, 64 magnitude bins (31.25–2000 Hz). Each request sends four phase bytes followed by four carrier/modulator/depth/gain quadruplets, not PCM. 36-byte request, 144-byte reply, both below 250 bytes. Explicit LE fields, fixed sizes, epoch/sequence, reserved bytes. The format is isolated; no existing cluster wire IDs or negotiation changed.

Single-control-task Scheduler owns one outstanding job. Local default; remote opt-in only. At 5 ms modeled acceptance lease, begin exact local fallback; at most one of 24 work slices per call. Expire at 25 ms, including recheck on publication. Caller must pass a monotonic wrapping microsecond clock, invoke within the timer modulus, provision/authorize the peer and validate exact packet length before constructing a fixed-size array. New epoch before sequence exhaustion. Never call from audio callback. No network or allocation in header. No production transport/RTOS integration, authentication, capability handshake, target timing or live PCM synthesis in this slice. Remote results must come from a trusted worker; identity/range checks alone do not authenticate or prove correctness.

Native test (assertions enabled; do not compile this test driver with NDEBUG):

    g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic demo.cpp -o demo
    ./demo frames.bin
    python replay.py ./demo out

Repeat with Clang; sanitizer run with -O1 -g -fsanitize=address,undefined. Windows binary pipe mode provided but not executed. replay.py is a blocking host-only test driver, not the portable scheduler: it computes an independent local oracle in advance, executes local kernel again on remote timeout, checks source endpoint/header/range and exact output, and measures loopback attempt and completion. The separate C++ fixture tests bounded scheduler transitions with a modeled clock, including wrap, expiry, wrong epoch, duplicate, range rejection and 17 loss recoveries. The 3-second WAV is offline 64-oscillator additive resynthesis from actual returned magnitudes, crossfaded per 40 Hz control frame, not physical playback.

2026-12-02 author evidence: GCC and Clang strict and Clang ASan/UBSan all pass; 63 analytic isolated bins plus silence; 120 scheduler jobs (103 remote, 17 local). GCC and Clang actual separate-process UDP each 120/120 clean remote and 103 remote + 17 freshly recomputed local on injected fault; 81 rejections each. All output streams SHA256 e93f686cd776e25e6cafbe874743317b0c46732a92c662cda731d32629aed36e. Both WAVs SHA256 f7eb16b4f5641dac0c48f7bacc7fe0001622c2803a45f254ae083e152d82d07e, peak 2176/32767. No subjective audition. Native GCC/Clang 2000-frame full compute 71445/83068 us; Job 696 bytes, Scheduler 860 bytes, LUT 130 bytes (host ABI). GCC clean loopback completion median 95.8 us, local pipe median 57.8 us; Clang 84.6/57.3 us. Native offload is still slower. 180 B application payload per control job, 7200 B/s at modeled 40 Hz excluding radio/network framing. No ESP32 measurements or compile claims.

Next: independent kernel/scheduler review; scoped CYD/S3/C3 compile-only benchmark with actual map and Windows replay, then provisioned transport adapter and nonblocking producer-first consumer coordinated with Platform. Keep local default until measured target net benefit; no cumulative admission requested, no autonomous hardware actions.
