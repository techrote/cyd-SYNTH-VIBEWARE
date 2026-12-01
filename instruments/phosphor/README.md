# PHOSPHOR M1 — gesture-painted optical resonance

Original TOUCH instrument for #6. Six feedback regimes and harmonic spectra: Ember, Glacial, Orchid, Verdure, Brass, Afterimage (scene order 1–6). The 80×50 indexed feedback plane is warped, diffused and decayed at 30 sample-clock ticks/s. Each quadrant's measured intensity governs one smoothed triangle voice; unpainted planes produce silence. Gesture speed changes the injection footprint. Two 4000-byte planes, 8100-byte host Engine; no full RGB565 buffer. Actual row rendering at 320×240.

Controls: top 20 pixels choose one of six scenes (also deliberate restart after Panic); center 200 pixels paint/drag, release stops injection; bottom left 120 pixels freeze/thaw feedback, next 120 clear, right 80 panic. Drag into panic also mutes. Native contact lease expires within five simulation ticks (nominal 166.7 ms, tick quantized). No multitouch or pressure assumed. The single-owner reference intentionally executes field updates inline with the sample clock for deterministic replay; it is NOT a qualified hard-real-time callback. M2 must separate bounded field stepping and immutable visual/feature exchange from DSP deadlines; verify audio endpoint, touch capture and target adapter before claiming playable interactive delivery.

## Reproduce
    g++ -std=c++17 -O2 -Wall -Wextra -Werror replay.cpp -o replay
    ./replay gcc
    clang++ -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer replay.cpp -o replay-san
    ./replay-san clang
    diff -qr gcc clang

Actual GCC 14.2 and Clang 17 ASan/UBSan PASS, six 8-second 24 kHz mono WAVs and six 320x240 PPMs byte-identical. 1,152,000 paired samples per compiler plus equally long blank-field ablation. Peak counts 7363,8192,8192,6474,7285,8192; all scenes have >191000 nonzero samples. 240 ticks per scene, freeze/clear/contact lease/panic/restart and row guards PASS. Original code only; read-only concept references Diviner main 7b1b37eec6ac126f334a0b008d91135071ea60fa and cyd-MHAC main 6549f280672a5eb5cf9478e32f002454599d0c40 README; no source/assets imported, no license assumed. Base bf08fb5a38a7fa692026af3bfb08943fb72506ef.

Native Linux reference PASS; Windows interactive, target build, physical and independent NOT RUN. Local git clone blocked by DNS, pio absent. M1 does not supersede independently qualified XENOBIO M4R or M5 author target pin; P10 embedded audio lifecycle remains HOLD pending PORT/PLATFORM coordination. No firmware, no shared changes, no merge. Next: real interactive Windows evaluator, split simulation/audio ownership, then CYD target adapter and qualification.


## Renaissance: painted optical cavities

The successor retains the original six operators and their unprepared audio path, and adds persistent geometry with delayed optical feedback. Start a stroke in the leftmost 12 pixels of the central field to draw reflective boundaries; drag inward and draw a chamber. Start in the rightmost 12 pixels to erase a path through that geometry. Release, then paint light normally inside the chamber. Single contact is sufficient for all operations.

Boundary state uses a 500-byte packed mask. A 4,000-byte echo plane stores the preceding optical state. Nearest-cell rays stop at the last unblocked sample, keeping advection/diffusion inside drawn walls. All loops have bounds fixed by the 80×50 field, six scene parameters and screen geometry. Evolution and feature extraction stay on the existing visual owner; the audio owner still consumes the same fixed four-voice control packet. No new visual loop enters Split::sample(). Host Engine size with the successor is 12,632 bytes; target map/stack and physical timing remain separate gates.

Once a boundary or eraser gesture activates the cavity mode, each quadrant's spatial gradients and temporal changes join optical population in its synthesis control. These features affect gain and a bounded pitch bend; the image also distinguishes growth from decaying traces. Geometry alone produces no sound on an empty field. Clear removes both geometry and field and returns to the original path. Panic retains the optical scene but mutes synthesis and ends the gesture; top scene selection restarts deliberately, as before.

The six scenes have different delayed-feedback strengths. **Glacial and Verdure in cavity mode are LAB regimes:** their negative echo emphasizes temporal differences and can produce clipped optical instabilities. Their numerical state remains bounded; useful visual/acoustic character still needs owner judgment. Ember, Orchid, Brass and Afterimage use positive echo mixing. This is an artistic discrete optical system, not a physical light simulation.

`renaissance_test.cpp` is the successor qualification fixture: six paired WAV/frame specimens, exact reference-versus-split PCM and graphics, empty-field ablation, matched geometry ablation, boundary containment, erase, freeze, scene/panic/lease/malformed input and thirty seconds of saturation/stress. Build it like the existing replay; an optional output-directory argument selects generated media. `--cavity-smoke` on the existing SDL evaluator exercises the boundary gesture through real SDL events and checks state and renderer readback. It retains the original refusal of dummy/offscreen video drivers for graphical qualification.

At source recovery on 1 December 2026, the expanded core had passed its existing GCC replay with the six historical audio signatures. The new cavity fixture, new SDL cavity smoke, target link and independent qualification had **not yet executed** because the cloud executor became unavailable. Fresh hosted results must establish their status; the presence of these fixtures is not a PASS.

**First gesture:** select a top scene and paint a bright arc. **Explore:** draw a chamber from the cyan left edge, excite its interior, erase a gap from the amber right edge, then compare positive and negative echo scenes. **Stress:** fill/erase dense boundaries while painting and switching scenes, then drag into Panic. **Judge later on CYD:** whether cavity structure changes sound usefully, whether the two edge gestures are practical, image continuity, sound continuity, response and any glitches. No physical FPS, latency, audio or touch claims are made.
