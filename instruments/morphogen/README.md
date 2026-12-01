# MORPHOGEN — chemical fronts as an instrument

Draft/HOLD, INSTRUMENT-RENAISSANCE-001. Original portable implementation; board wiring derives from this repository's MEMBRANE target at b9f86bd0d0a1b456bffebd0afb88fb6a0f66da39. No external synthesis or reaction-diffusion source was copied.

A 40×25 Gray–Scott reaction/diffusion sheet generates the sound and image. Four movable probes listen to **front geometry and turnover**: boundary strength chooses harmonic ratios, directional gradients bend frequency, and changing fronts excite amplitude.

## Play

Tap to seed and start, then draw a trail. Chemistry continues after confirmed release. Six numbered top regions select scenes; changing a scene resets deterministically and requires release before playing.

The bottom regions are **SEED / INHIBIT / PROBES / PANIC**. Seed grows reagent; inhibit erases reaction sites; probe mode relocates one of four pickup crosses on each new gesture. Dragging moves the selected white probe. One physical contact suffices. Q quits the desktop evaluator; Esc panics.

First seed a ring, erase through it, then place a probe on the boundary. Compare quiet-region and front pickups. Hold seed while moving around the sheet as the stress gesture. Judge front-to-sound causality, pickup readability, release and panic. Physical sound, feel, LCD cadence and stability are untested.

| Scene | Implemented chemical regime |
|---|---|
| Coral | Medium feed and broad colonies |
| Mitosis | Low feed and stronger removal |
| Labyrinth | High feed and removal |
| Frontier | Low resource inflow |
| Islands | Many initial colonies |
| Metabolism (LAB) | Bounded population-to-resource feedback and periodic regime change |

These are parameter regimes, not guarantees of physical behavior or acoustic quality.

## Bounds and scheduling

Four Q12 concentration arrays, four probes and four interpolated Q15 oscillators. Chemical update and PCM use integer arithmetic. Edges wrap. One row advances every 16 samples; a complete step takes 400 samples at 24 kHz. No catch-up loop, dynamic allocation or callback rendering. Authored fundamental pitches stay below 1 kHz; synthesis is not claimed perfectly band-limited.

The SDL callback exclusively owns the engine. A bounded 64-event SPSC ring sends input; overflow requests panic. Three snapshot slots use atomic exclusive ownership. Rendering never locks audio; a stalled display loses snapshots. Contact expires after 125 ms without input. Invalid contact panics, and held contact cannot undo panic until confirmed release. Normal release deliberately leaves autonomous chemistry sounding.

Tests print host sizeof receipts. Core size is statically constrained below 10 KB; snapshots are about 2 KB. Target maps are a separate gate. No full target framebuffer, PSRAM, radio or SD is required.

## Build and evidence

```sh
cmake -S instruments/morphogen -B /tmp/morphogen -DMORPHOGEN_DESKTOP=OFF
cmake --build /tmp/morphogen
ctest --test-dir /tmp/morphogen --output-on-failure
/tmp/morphogen/morphogen_replay --media /tmp/morphogen-media
```

With SDL2 development files installed, omit MORPHOGEN_DESKTOP=OFF. The evaluator provides simulated single touch and native PCM playback. --smoke sends SDL input and checks renderer readback plus callback silence after panic. SDL_VIDEODRIVER=dummy is a headless graphical API check, not an observed window or physical screen.

Replay covers six scenes, block partitioning, 120 seconds of malformed contact/scene churn, panic, held suppression, expiry, rendering and gain/DC bounds. Session tests cover overflow, presentation starvation and concurrent publication.

Before cloud-host loss, GCC/Clang replay produced 12/12 byte-identical WAV/PPM pairs after fixing unspecified PRNG argument evaluation order. GCC ASan/UBSan and SDL dummy smoke passed. This source was reconstructed from recorded tool history and requires fresh hosted qualification. Reconstruction adds explicit cstdlib, safe test-thread joining, toolbar non-injection and negative-coordinate rejection. Final numbered controls were not compiled before host loss. Prior local results are not exact-source acceptance of this reconstruction.

```sh
pio run -d instruments/morphogen -e cyd-morphogen-digital
```

The target has an independent digital PCM task and immutable strip rendering. It **does not configure GPIO26, DAC, I2S or an amplifier**. PCM feeds a diagnostic hash. This is an engineering compile/link candidate, not a sound-producing owner firmware. Audio-backend convergence remains with PLATFORM. Inherited XPT2046 rights review and board/touch-profile checks remain HOLD.

No flashing. Target timing, runtime heap/stack, sound, touch latency, LCD quality and physical acceptance are NOT RUN.
