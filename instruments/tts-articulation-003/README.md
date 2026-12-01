# TTS-ARTICULATION-003 — staged instrument feasibility [Draft/HOLD]

Tracks #27. Frozen predecessor #25 at 6a3de390056c85b1fd93b8bdcdbfa1e7a47382cd; no predecessor files changed. Shared PLATFORM P26 `57859079fac8bf8253cca8aaff2a463f6578b2f5` (four hosted workflows success). P27 DMA and physical outputs NOT adopted. No flashing, radio, installable BIN, release or merge.

## Four-instrument handoff

| Instrument | Interface | Stage |
|---|---|---|
| VOCALIS | direct mouth/phoneme/phrase gestures | 002 frozen; existing QA and artifacts |
| PHONOGRID | three-page phoneme sequencer | 002 frozen; existing QA and artifacts |
| XENOLALIA | habitat and agent interventions | 003 candidate; independent QA pending |
| SPECTRAL MOUTH | editable sparse spectral trajectories | 003 candidate; independent QA pending |

XENOLALIA: eight fixed agents, four phones each, seeded xorshift, register differences, fixed turn allocation, symbolic imitation only, foreign-phone refusal, mutation, habitat path test. No semantics or cognition claim. Yellow is active digital speaker; cyan selected; wall/erase, pressure, four motif slots; AUTO cycles, SOLO selected one phrase. Positive imitation is required by replay; adjacent inventories have explicit overlaps. Negative fully blocked habitat retained alongside normal run. Agent count, motif and memory bounded. No acoustic descriptor feedback; no network or multiple voices.

SPECTRAL: each of up to 48 source tokens becomes a cell with three sparse resonant bands, pitch, voicing and duration; per-32-sample interpolation, shared resonator primitive, compact excitation. The display is **planned** spectrum, not FFT. Pending vs applied is producer state, not audible-device acknowledgement. F1/F2/F3 selects band, ERAS toggles erasing, UNDO toggles one saved scene, REC/STOP captures at most 96 spectral edit events with digital producer-block timestamps; RPLY restores the captured initial scene and applies events at their recorded block offsets; FULL explicitly indicates capacity exhaustion. Panic/mode changes cancel the timeline. MODE switches phrase/free, PLAY restarts, PAUS toggles pause, LOOP toggles loop, bottom scrub restarts at selected cell. Pitch/voice/time edit lanes. On Windows F2 switches instruments, F3 starts/toggles looping, typing replaces text in spectral mode, Escape cancels. Baseline phrase and free mode available on CYD. No free text entry on CYD yet. No dense FFT, no acoustic resynthesis, no measured intelligibility claim.

Panel is a serialized owner, fixed arrays, no full frame target allocation; Windows uses a desktop-only DIB. Software-clock sink is exercised with real generated PCM, but target ticks are simulated, not ISR; target is digital-only. A producer-ahead playhead is not a DAC acknowledgement. Windows uses actual waveOut submit path in UI thread, no endpoint is separate from open/write failure. Focus and capture loss invalidate; cancellation rejects held input until release. UI-thread scheduling is a feasibility choice, not a measured low-latency guarantee. No auxiliary cluster pending actual bottleneck measurement.

## Renaissance spectral continuity and headroom

SPECTRAL MOUTH now owns a fixed 32-sample coefficient clock. Frequencies, gains, pitch and excitation mix glide towards the trajectory. Smoothed sounding-formant markers supplement the planned curves. Arbitrary caller block sizes no longer restart interpolation. Gesture replay advances from generated sample counts in 128-sample quanta; capture is not sub-quantum sample-exact.

The existing limiter could reintroduce DC after the preceding high-pass. A bounded post-limiter mean estimator removes that offset. Explicit half gain reserves the subtraction excursion; this intentionally lowers the level while retaining the clipped waveform's character. Panic/reset clears the estimator. The actual free-spectrum example changed from -455.426 to 0.400 mean PCM counts and from 12,000 to 8,276 peak. A separate warm looping-score regression changes from -243.800 to -0.230 counts; bypassing the correction makes it fail. These are numerical witnesses, not physical sound-quality or intelligibility judgments.

The shared panel accepts a held field gesture dragged directly into PANIC for both XENOLALIA and SPECTRAL MOUTH. Repeated held panic cannot restart or repeatedly advance the cancellation epoch. Release rearms interaction.

`../tts-collection/renaissance_test.cpp` covers partition invariance, mid-quantum edits, shortened cells, gesture replay, malformed edits, buffer bounds, DC/headroom, pause/restart and held-drag panic. Exact hosted results are linked from [PR #41](https://github.com/techrote/cyd-SYNTH-VIBEWARE/pull/41). Host Spectral/Panel sizes are 3,248/5,532 bytes; target static RAM and runtime stack/heap are separate quantities.

## Reproduction

From repo root checkout exact P26 to platform-pin, then:
```sh
cmake -S instruments/tts-articulation-003 -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```
CI generates original PCM/PPM and compares deterministic seeds, isolated habitat, applied edits, undo, loop/pause, panic, exact P26 ClockSink starvation, common corpus, mixed touch/render/audio workloads. Target links XPT2046/LovyanGFX + actual core + TypedStrip and ClockSink; no physical backend. All results pending until exact-run execution; host elapsed and sizeof are not CYD CPU/heap/stack measurements. Windows packaging and target receipts pending.

Remaining: verify hosted jobs, improve UI labeling/status, independent timed gesture review, true applied-vs-requested playhead timing, compare alternative DSP workloads, inspect corpus and negative specimens, independent QA, physical touch/audio/frame/heap/stack/underrun gates via #26 and PLATFORM. No cluster qualification because no cluster mode. Owner endpoint playback not proven by hosted no-endpoint.
