# TTS-ARTICULATION-001 — VOCALIS + PHONOGRID

Draft/HOLD implementation family for issue #24. No merge, firmware installation or physical flash is authorized by this branch.

This checkpoint deliberately owns only `instruments/tts-articulation/` plus its dedicated workflow. It does not modify shared PLATFORM, TOUCH, HYBRID, QA or integration code.

## Design

Both instruments use the same family-local, portable C++17 speech primitive:

- 24 kHz mono candidate sample rate.
- Fixed-capacity data structures.
- No allocation, locks, I/O or display work inside `FormantVoice::render`.
- Three bounded resonators driven by a deterministic glottal/noise source.
- 16-phone embedded table plus a small bounded grapheme-to-phone mapper.
- Text parsing is intentionally approximate and is **not** claimed as a linguistically correct G2P implementation.
- Immediate panic path resets the voice and emits zero output.
- Native and target code use the same DSP core.

The speech primitive remains inside this family until a second unrelated consumer proves that repository-wide extraction is justified.

## A — VOCALIS

VOCALIS is a continuous articulatory instrument rather than a parameter panel.

### Touch surface

- Central field: tongue/frontness and aperture. These directly determine F2/F1 for vowel-like phones.
- Left rail: pitch, approximately 80–400 Hz.
- Right rail: vocal effort.
- Phone ribbon: AA, EE, OO, MM, FF, SS, RR, HH.
- Bottom actions: automatic phrase playback, articulation recording, gesture loop, breath/noise mode, panic.

The visual mouth is causal: mouth aperture, tongue marker, current phone colour and displayed formant/level markers derive from actual synthesis control/snapshot state.

`Surface` records up to 128 articulation points. Recording and replay are control-rate operations; the audio callback only consumes published bounded control state.

`Engine` also supports sample-clock automatic phrase playback. Native replay accepts:

    vocalis_replay --text "your phrase"

The Windows evaluator accepts typed ASCII text while running; Space toggles automatic phrase playback.

## B — PHONOGRID

PHONOGRID is a spatial phonetic composition system, not a generic drum grid.

- 16 time cells.
- Eight visible phone rows for direct painting.
- Separate expressive edit strip with four layers: pitch, duration, stress and articulation transition.
- Bottom actions: play, loop, deterministic mutation, edit-layer cycle, panic.
- Text-derived phrases can be imported into the grid.
- Sample-clock playback uses per-cell duration and transition semantics.
- Transition interpolation is partition-invariant: internal 32-sample articulation quanta survive arbitrary host block boundaries.

The Windows evaluator accepts typed ASCII text and imports it into the spatial sequence on Enter.

## Files

- `common/speech.hpp` — phone table, bounded text parser, exchange helper and formant voice.
- `vocalis/core.hpp` — touchscreen semantics, gesture recorder, phrase player and RGB565 virtual mouth.
- `phonogrid/core.hpp` — spatial sequence model, edit layers, mutation, sample-clock engine and RGB565 grid.
- `*/replay.cpp` — deterministic regression, safety checks and WAV/PPM specimen generation.
- `*/windows.cpp` — Win32 GDI + waveOut same-core audition candidates.
- `target/` — **compile-only** ESP32 portable-core probe. It intentionally owns no timer, DAC, I2S, display or touch peripheral.
- `platform_probe.cpp` — compatibility test against the pinned shared PLATFORM `ClockSink`; it does not copy or replace that implementation.

## Shared PLATFORM dependency

The current main branch does not yet contain the active sample-clock backend. The inspected dependency is:

- PLATFORM PR #16: `CYD-PLATFORM-001`
- inspected head: `6623e3b4fd26513f7d516f513d024b397245818e`
- `platform/dac-lifecycle/clock_sink.hpp`

CI checks this exact pin out separately and compiles/runs `platform_probe.cpp` against it. This keeps the TTS branch from creating a competing DAC timer owner.

Actual target audio/touch/display integration is therefore a later gated task. The target compile probe only establishes that both portable speech engines fit the ESP32 C++ toolchain; it is not a playable CYD firmware and no installable binary is intentionally published.

## Native qualification at author checkpoint

Executed locally on the implementation source before publication:

    c++ -std=c++17 -O2 -Wall -Wextra -pedantic vocalis/replay.cpp
    c++ -std=c++17 -O2 -Wall -Wextra -pedantic phonogrid/replay.cpp
    clang++ -std=c++17 -O1 -g -fsanitize=address,undefined ...
    cmake -S . -B cmake-build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build cmake-build
    ctest --test-dir cmake-build --output-on-failure

Observed author-host results:

| Candidate | Optimized replay | ASan/UBSan replay | PCM specimen | RGB565 specimen |
|---|---|---|---|---|
| VOCALIS | PASS, 72,000 samples | PASS | `vocalis.wav` | `vocalis.ppm` |
| PHONOGRID | PASS, 96,000 samples | PASS | `phonogrid.wav` | `phonogrid.ppm` |

Representative optimized host throughput during this checkpoint was about 1,900–2,300× real time; sanitizer throughput was about 1,100–1,400× real time. These are ordinary CI/container CPU measurements and **not CYD performance claims**.

Regression coverage includes:

- bounded PCM;
- immediate panic silence;
- arbitrary host-block partition parity;
- deterministic text parsing/mutation;
- fixed-capacity gesture recording;
- grid transition continuity;
- actual RGB565 row rendering from current state;
- 500,000 concurrent control-snapshot publications with no torn read, using sequence-validated lock-free 32-bit atomic words.

Initial specimen hashes from the author-host run:

- `vocalis.wav` — `0db609c562c40662aece32a32acd2cd202874ad121b143a5ec0ae5f73c485089`
- `phonogrid.wav` — `30a895a394fe9ffbddbc1bdc335978a937263110a87415aaf6a9a7c42ccf21f6`
- `vocalis.ppm` — `b7b8d3e436a46024b342241162b2737ad83049f372703313bd40ead8a7603d2f`
- `phonogrid.ppm` — `563d430f820684dff46dbabebfe4513da44c6812902f94e7965631480e606966`

Hosted author CI run 46185240242 reproduced the branch at checkpoint 59453a4936687454b1b16bdfe2dc65ec49af1f8f: native, Windows build/replay and compile-only ESP32 core jobs all PASS. Native CI also PASSed the exact pinned PLATFORM ClockSink compatibility probe. The succeeding workflow amendment adds sanitizer coverage for the concurrent snapshot exchange and hosted GDI smoke/extracted-package execution; the current PR conversation records the final exact-head result. Independent QA remains separate.

## Qualification matrix

| Gate | Status at this checkpoint |
|---|---|
| Concept / distinct behavior | PASS — two materially different touch instruments |
| Linux portable core | PASS — author GCC + Clang ASan/UBSan |
| Deterministic PCM/render replay | PASS — author checkpoint |
| Shared sample-clock compatibility | PASS — author exact-copy probe + hosted exact-pin PR #16 ClockSink probe on run 46185240242 |
| Windows native replay | PASS — hosted MSVC build + CTest on run 46185240242 |
| Windows graphical audition | BUILD PASS on run 46185240242; hosted GDI smoke added in succeeding exact-head workflow |
| ESP32 portable-core compile | PASS — hosted PlatformIO compile-only job on run 46185240242; no BIN artifact published |
| CYD audio/touch/display adapter | BLOCKED intentionally on shared PLATFORM convergence |
| Physical touch/audio/frame/heap measurements | NOT RUN — hardware required |
| Wireless S3/C3 offload | NOT APPLICABLE to M1; standalone path retained |
| Independent QA | NOT RUN |
| Merge / release / flashing | HOLD |

## Next engineering work

1. Have independent QA reproduce the exact-head native, Windows graphical and target-core evidence.
2. Consume a frozen qualified PLATFORM sample-clock revision rather than copying timer ownership.
3. Build the real CYD strip/touch/audio adapter and measure render/audio coexistence on hardware.
4. Add low-memory editable phoneme dictionaries/rules only if measurements justify them.
5. Develop XENOLALIA and SPECTRAL MOUTH after the first two candidates have a physically evaluated baseline.
