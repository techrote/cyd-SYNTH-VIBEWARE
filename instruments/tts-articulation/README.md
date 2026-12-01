# TTS-ARTICULATION-002 — VOCALIS + PHONOGRID

Draft/HOLD implementation family for issue #24 and principal PR #25. No merge, firmware installation, physical flash, release, or physical-performance claim is authorized by this branch.

The 002 pass corrects lifecycle and text-import defects identified after TTS-ARTICULATION-001, expands the speech model, consumes the qualified shared PLATFORM contracts that are currently usable, adds a real CYD touch/display engineering adapter, and strengthens Windows/live-audio qualification. Physical analogue audio remains gated by PLATFORM evidence.

## Evidence boundaries

Three evidence classes are kept distinct:

- Desktop/native: portable DSP, deterministic replay, RGB565 rendering, Win32 interaction and waveOut where an endpoint exists.
- Target-build: classic ESP32 compile/map evidence for the real CYD front-panel adapter and the exact shared PLATFORM headers it consumes.
- Physical-board: timing, heap, touch latency, analogue audio, underrun and frame-coexistence evidence. This is not yet claimed by this branch.

Hosted target compilation or host throughput must not be described as physical CYD performance.

## Shared speech core

Both instruments use the same family-local C++17 synthesis primitive at 24 kHz mono:

- fixed-capacity state and phrases;
- no allocation, locks, I/O or display work inside the audio render primitive;
- three bounded resonators with deterministic glottal/noise excitation;
- explicit reset of oscillator, resonator, envelope, high-pass and noise-generator state;
- expanded vowels, diphthongs, nasals, stops, fricatives, affricates, liquids and glides;
- voiced/unvoiced contrasts including P/B, T/D, K/G, F/V, S/Z and TH/DH;
- explicit NG, SH/ZH, CH/JH and EY/AY/OW/OY/AW classes;
- bounded 32-sample articulation/coarticulation quanta;
- immediate panic silence with complete cached-articulation invalidation.

The grapheme converter remains intentionally compact and approximate. It is not represented as a linguistically complete English G2P system.

### Explicit input outcomes

Text and phoneme parsing report valid, empty, unsupported characters, unsupported language/non-ASCII, invalid explicit phonetic input, truncated phrase, or deliberately accepted partial phrase.

Empty or wholly unsupported text produces no fallback vowel.

The explicit phoneme parser accepts the repository common-corpus notation, including ARPAbet-style stress suffixes and aliases such as IY, UW, AO, P/B/T/D/K/G, TH/DH, ZH, NG and PAU.

## VOCALIS

VOCALIS is a continuous articulatory instrument.

### Direct surface

- central field — continuous frontness/aperture mapped to the actually applied direct F2/F1 controls for vowel-like articulation;
- left rail — approximately 80–400 Hz pitch;
- right rail — vocal effort;
- two-row phone ribbon — eight directly selectable vowels plus eight directly selectable stop/fricative consonants;
- bottom actions — automatic phrase playback, gesture recording, gesture replay, breath/noise mode and panic.

The virtual mouth, resonant-energy markers and level indicator are derived from current applied control/synthesis state rather than a disconnected animation.

Gesture recording retains up to 128 bounded points. Manual articulation, automatic speech and gesture replay explicitly cancel conflicting modes so stale automatic state is not reasserted.

### Phrase lifecycle

VOCALIS now detects a changed phrase while playback is active, resets previous articulation/excitation state before starting the replacement, resets cleanly across panic, supports bounded onset coarticulation, gives EY/AY/OW/OY/AW explicit formant trajectories, and produces silence after a completed non-looping phrase.

The Windows evaluator accepts typed ASCII text while running. Space toggles automatic phrase playback. Editing text during playback publishes a bounded replacement phrase to the production audio worker.

## PHONOGRID

PHONOGRID remains a 16-cell spatial instrument at any one time, but the sequence model now retains up to three chained pages (48 steps).

### Direct surface

- 16 visible time cells;
- five banks of eight directly paintable phoneme classes;
- expression strip with pitch, duration, stress and transition layers;
- chained phrase pages without replacing the immediate 16-cell interaction;
- deterministic mutation;
- actual applied playhead/voice feedback.

The five paint banks cover vowels, diphthongs/sonorants, voiced/unvoiced stops and affricates, voiced/unvoiced fricatives, and liquids/glides/nasals.

Bottom controls intentionally use upper/lower halves to avoid a menu hierarchy:

- Play: upper half pause/play, lower half explicit restart.
- Loop: upper half loop toggle, lower half phrase-page cycle.
- Mutate: deterministic mutation.
- Layer: upper half expression-layer cycle, lower half phoneme-bank cycle.
- Panic: immediate cancellation and transport invalidation.

### Corrected transport lifecycle

The engine has explicit Stopped, Playing, Paused, Completed, Looping, Cancelled and Restarted states.

A completed non-looping sequence no longer strands its index at the terminal position. A new play request, or explicit restart revision, begins cleanly from the start.

Panic clears the sequence index, remaining duration, previous phoneme, cached articulation quantum, quantum duration, voice/resonator/excitation state, playhead and transport state.

Regression coverage deliberately interrupts inside a 32-sample articulation quantum, panics, restarts and compares the output against a fresh engine.

### Import capacity

Phrase import reports accepted token count, parse outcome and page count. Up to 48 tokens are retained across three pages. Longer source phrases report truncation rather than silently dropping everything after cell 16.

The Windows evaluator imports text on Enter, displays input/capacity/page/transport status, uses F5 for explicit restart and Page Down for phrase-page cycling.

## Common first-wave TTS corpus

common/corpus.hpp pins the 17-item comparison set currently used by the ESP32-S3 TTS programme (USBaudio-ESP32S3 PR #30, source head observed during 002: 4927113c5d0f58e0ce7f03d45f19bdd5d186cd59).

corpus_replay.cpp runs every item through both actual cores and emits:

- vocalis-common-corpus.wav
- phonogrid-common-corpus.wav

The corpus includes ordinary text, broad coverage, consonant/vowel contrast, statement/question material, punctuation, long-form speech, explicit phoneme rows, diphthongs and pitched-vowel cases. Bounded truncation is reported rather than hidden.

These specimens are comparative synthesis evidence, not intelligibility certification.

## Shared PLATFORM convergence

The current exact PLATFORM dependency is PR #16 head:

e3152c9127bd0c780f64c244274838fd1d69fec2

The TTS branch consumes two demonstrated contracts from that exact pin:

1. platform/dac-lifecycle/clock_sink.hpp — bounded sample-clock queue/invalidation contract.
2. platform/row-batch/typed_strip.hpp — typed synchronous RGB565 strip submission.

platform_consumer.hpp is an instrument-side producer only. It does not own a timer, DAC, I2S, DMA, display or touch peripheral. Its probe verifies priming, start, starvation fault, fail-closed invalidation, panic-era queue discard and re-acknowledgement for both VOCALIS and PHONOGRID.

PLATFORM P17 hosted target/MSVC qualification passed at this head, while its own evidence explicitly retains physical/ISR/analogue-audio HOLD. The P17 ClockSink remains byte-identical to P16; this branch consumes that contract but does not start the P17 timer/DAC driver or claim physical audio qualification.

## CYD front-panel engineering profile

target/ is no longer a portable-core-only specimen. It compiles a real ESP32-2432S028R front-panel adapter using the same dependency family already demonstrated in the current PORT lane:

- LovyanGFX 1.2.32;
- XPT2046 Touchscreen 1.4;
- espressif32 7.1.3;
- shared qualified PLATFORM typed four-row strip;
- actual VOCALIS and PHONOGRID core synthesis;
- bounded 128-sample production cadence;
- BOOT-button instrument switching;
- XPT2046 touch mapped into the actual instrument surfaces;
- no full-frame framebuffer;
- no timer/DAC/DMA/I2S ownership.

The adapter keeps a digital PCM witness and performs a boot-time shared ClockSink contract probe. That is integration evidence only; it is not an audio-output substitute.

No installable BIN is intentionally published while physical audio remains gated. Target artifacts are ELF/map/build receipts only.

## Windows live path

Both Win32 evaluators retain endpoint-independent GDI/core smoke coverage and add --waveout-smoke.

--waveout-smoke starts the same production waveOut worker used for interactive audition. Success requires the real waveOut device to open, the window to render, buffers to be submitted through waveOut, and at least one submitted buffer to contain non-zero synthesized speech.

Exit code 77 means the hosted machine has no usable audio endpoint. That is recorded as an environmental no-endpoint result rather than a false playback PASS. Other nonzero results are failures.

Interactive builds also retain capture-loss/focus-loss cancellation, live text editing, phrase replacement, rapid pointer interaction and panic/restart paths for owner audition.

## Reproducible qualification

The dedicated workflow performs:

- Linux Release build + CTest;
- GCC/Clang replay and ASan/UBSan coverage;
- concurrent exchange test;
- common-corpus rendering;
- exact qualified PLATFORM P17-head ClockSink consumer probe;
- Windows MSVC static-runtime build and CTest;
- packaged and extracted GDI smoke;
- packaged and extracted production waveOut path probes;
- PE runtime-import inspection;
- manifest/checksum verification;
- classic ESP32 CYD front-panel target build against exact qualified P17-head headers.

Native artifacts contain individual WAV/PPM specimens plus both common-corpus WAVs. The Windows audition package contains the interactive programs, replay programs, individual specimens, common-corpus specimens, source receipts, dependency inspection and waveOut endpoint receipt.

## Current gate matrix

| Gate | 002 disposition |
|---|---|
| B1 one-shot restart | Implemented + adversarial regression |
| B2 stale articulation/panic | Implemented + fresh-engine equivalence regression |
| B3 empty/unsupported text | Implemented + explicit outcomes |
| B4 >16-token PHONOGRID import | Implemented — three pages / 48 steps + explicit truncation |
| Expanded phonetic inventory/coarticulation | Implemented; compact/approximate, not linguistic certification |
| VOCALIS articulation/gesture/phrase replacement | Implemented |
| PHONOGRID banks/pages/restart/mutation | Implemented |
| Shared ClockSink consumer | Implemented against exact qualified P17 head |
| Shared typed RGB565 strip | Implemented against exact qualified P17 head |
| Windows production waveOut probe | Implemented; endpoint-dependent |
| Common first-wave comparative specimens | Implemented |
| CYD touch/display target build | Qualification required on final 002 head |
| Physical analogue audio | HOLD on PLATFORM physical/ISR qualification |
| Physical timing/heap/underrun/touch/frame evidence | NOT RUN |
| Auxiliary S3/C3 speech offload | Deferred; standalone CYD remains mandatory |
| Independent QA | Required |
| Merge/release/flash | HOLD |

## Outstanding physical dependency

The precise blocker is not portable speech generation, touch, RGB565 rendering or the sample-clock consumer contract.

The outstanding physical gate is a qualified board-level audio backend with retained ownership/lifecycle evidence: actual timer/DAC (or an explicitly approved alternative), ISR safety, emergency invalidation, analogue output, underrun behavior and coexistence with touch/display on the target board.

Until that evidence exists, this family remains physically unqualified even if hosted native, Windows and target-build jobs pass.

## Next families

XENOLALIA and SPECTRAL MOUTH remain the next instrument families after VOCALIS and PHONOGRID receive final hosted 002 qualification, independent QA and the required owner physical gate.
