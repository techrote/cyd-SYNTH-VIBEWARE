# PHASESPACE — phase-memory basins [Draft/HOLD]

A fourth coupling topology adds a signed phase-attraction field. The upper surface attracts the oscillator phases toward a common orbit; the lower surface repels them toward an opposed orbit. The centre approaches free relative motion. A bounded, slowly evolving phase memory shifts the effective basin as the oscillators move. The M alternate gesture adds a second harmonic to the phase potential, creating another behavioural regime. This is an implemented delayed coupling system, not a claim of mathematical chaos.

The six existing patches select different coupling strengths, detuning, waveform mixture and fundamental versus double-frequency relation. X still plays continuous or quantized pitch. Existing captured gestures, playback speed and reversal also drive this topology. Actual oscillator geometry remains the rendered trail; a cyan/magenta centre marker shows the signed field and four small bars identify the new mode.

## First gesture

Press M, drag into the top 32 pixels of the field and release. Four bars appear over M. Touch and slowly sweep from the upper to lower half: this moves from attraction through weak coupling into repulsion.

## Explore

- Start with Flux and hold near the top, then near the bottom, inspecting the orbit geometry.
- Tap M to add/remove the second phase well while retaining the phase-memory topology.
- Capture an R gesture crossing the centre, then alter its speed and reverse direction.
- Compare Glass, Lock and Flux, and switch Q between scale and continuous pitch.

To return to an earlier topology, drag from M into the left, centre or right part of the field below its top 32 pixels. The original independent, directed and mutual regimes retain their exact prior PCM behavior.

## Cloud qualification

GCC14.2 strict-warning build: original replay PASS (1,303,267 checks), including all frozen legacy patch/topology/gesture PCM hashes. New replay PASS (1,404,031 checks with generated media), including 17/111 versus 128-sample partition identity, all six patches, alternating force extremes, waveform/quantization changes, finite bounded field memory, headroom, exact panic zero and memory reset.

A direct actual-core phase witness measures 0.001840 turns separation under attraction and 0.495782 under repulsion for the tested Flux setting after 64,000 generated samples. This demonstrates the intended causal regimes for that setup, not an exhaustive stability theorem. Clang19 ASan/UBSan PASS (1,404,024 checks without media); LeakSanitizer disabled because container ptrace prevents execution. The long native test generates 57.6 seconds across six settings. Host Engine size 3,660 bytes, eight more bytes for force/memory, no dynamic allocation.

`renaissance_test.cpp OUTPUT_DIRECTORY` emits six 320×240 core-derived PPMs and `phase-basin-performance.wav`. The old sample-path lookup tables and strict floating-point contract are retained. The fourth topology uses two extra table interpolations only while selected; actual classic ESP32 timing remains to be measured.

## Later owner assessment

Stress the Flux phase-memory mode with fast reverse gesture playback, switch M/Q, then panic. Judge expressive contrast, phase-trail clarity on the LCD, touch reliability, acoustic harshness and audio continuity. All physical timing, display, acoustic and stability observations remain NOT RUN.
