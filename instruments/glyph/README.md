# GLYPH — draw an executable score

Draft/HOLD, INSTRUMENT-RENAISSANCE-001. Original bounded geometry/synthesis implementation. The concrete Session/SDL/target adapter pattern is reused from sibling MORPHOGEN in this mission; no universal plugin framework or external handwriting recognition is introduced.

Four paths hold up to 64 points each. Cursors move by approximate arc length. **Open strokes bounce; closed strokes circulate.** Height determines a harmonic pitch region, corners excite and color voices, and close encounters between moving cursors produce shared pulses and visible rings. The lines are the score and the current sound-generating geometry.

## Play

Draw a curve and release. A tap creates a small eight-point closed cell, so one gesture immediately changes the instrument. Six numbered top regions select starting scores. New strokes replace four lanes cyclically; long drawings compact deterministically when the fixed point capacity fills.

The bottom regions are **DRAW / WARP / ERASE / PANIC**. Warp selects the nearest vertex and moves it with its two neighbors on either side. Erase removes the nearest path. Closed-path warping wraps around the vertex list. A held contact cannot restart after panic until a release.

First draw a loop, then an open zigzag. Watch circulation versus bounce and listen to the corners. Warp the loop while cursors pass through it. Place paths across one another and watch for cursor encounter rings. The demanding gesture is a long dense scribble followed by continuous warping. Judge timing, pitch continuity, shape readability, contact release, noise and panic on the later physical device. No physical observations are claimed.

| Scene | Executable geometry |
|---|---|
| Orbits | Four compact closed paths |
| Crossing | Intersecting horizontal/vertical wave paths |
| Braids | Four interwoven open waves |
| Sigils | Intersecting stars and a diamond |
| Rain | Open descending angular paths |
| Palimpsest (LAB) | Closed paths rewrite one bounded vertex per lane every two seconds |

Palimpsest is an implemented exploratory regime. Its sound changes only through the altered geometry; it does not generate unrelated random notes.

## Resource and audio ownership

No dynamic allocation in the core. Four fixed 64-point arrays, four voices, six encounter markers and eight trail positions per lane. A static assertion keeps the core below 4 KB. Four-voice geometry runs once per 96 samples (250 Hz at 24 kHz); at most one segment transition occurs per voice per tick. Degenerate short segments have a one-pixel minimum length. Input decimation and nearest-point selection remain bounded.

The interpolated Q15 sine voices glide towards geometry-derived pitches. Corner energy is bounded. Erased voices explicitly converge to exact silence rather than leaving an integer-smoothing residue. Panic is immediate when applied by the audio owner. The Session observes requests at callback boundaries, with a bounded queue and three exclusively owned snapshot slots. Display work never locks the audio owner.

Target memory, flash and deadline evidence must come from builds and later execution. No PSRAM, radio, auxiliary node, SD or full target framebuffer is required.

## Reproduce

```sh
cmake -S instruments/glyph -B /tmp/glyph -DGLYPH_DESKTOP=OFF
cmake --build /tmp/glyph
ctest --test-dir /tmp/glyph --output-on-failure
/tmp/glyph/glyph_replay --media /tmp/glyph-media
```

With SDL2 installed, omit GLYPH_DESKTOP=OFF to build the single-touch native evaluator with audio. Mouse paints, Q quits and Esc panics. The --smoke switch uses dummy audio while checking actual SDL event handling, renderer readback and PCM panic. Headless dummy video is labeled separately from an observed window.

Replay generates six paired six-second WAV/PPM examples and tests block partitioning, closed-cell/tap construction, warp, erase silence, 2,000-point capacity stress, invalid contact, panic, lease expiry, strip bounds and 120 seconds of randomized scene/input replay. Session tests stress overflow and concurrent snapshot ownership.

This prototype was implemented through immutable GitHub objects after the cloud executor failed. Hosted compilation and execution are required before any PASS classification. Follow the successor PR's exact-source evidence; source review alone is not execution.

```sh
pio run -d instruments/glyph -e cyd-glyph-digital
```

The digital engineering target independently generates PCM into a diagnostic hash and renders immutable four-row strips. It **does not enable DAC, I2S, GPIO26 audio or an amplifier**. This is a build candidate and later platform-integration input, not a sound-producing owner firmware. Inherited target dependency rights, board identity and touch-profile HOLDs remain. No flashing or physical audio/display/latency/stability claims.
