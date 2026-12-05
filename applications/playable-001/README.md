# VIBEWARE PLAYABLE-001 — native application / Draft HOLD

This is a desktop-only convergence on published donor head 2caf7e1db461759be9ed99d0a8ef76f1ec23f184 (#62). It does not compose or activate the withheld PLATFORM cumulative runtime. Existing donor files remain unchanged, not forked; see DONORS.txt. MEMBRANE has one authenticated build-local compatibility adaptation: its original bounded material-selector expression is explicitly converted to unsigned to satisfy MSVC C4267 under /W4 /WX. CMake checks both the original and generated SHA256; no DSP arithmetic or table change. No physical board, firmware, SDK or mainline changes.

## Play

Windows engineering ZIP (when built): extract all files to one directory, double click **Start VIBEWARE.cmd**. No installed compiler or Python is intended. Linux: configure and build below; install the SDL2 runtime if absent. The 640x480 desktop window is a 2x view of the actual 320x240 RGB565 surface. The six top touch regions select PHASE, GRID, MEMB, BIO, SPEC or STOP; a confirmed release is required after STOP or switching while held. The original instrument panel occupies the remaining 214 lines, with its coordinates mapped back to the exact donor surface.

- PHASESPACE: hold and move in the main XY field; bottom six patch tiles, Q quantize, M modulation, R gesture-loop controls, panic at far right. The lettered bottom tiles are donor touch controls, not keyboard shortcuts.
- CHRONOGRID: select scene at top of instrument panel, paint the four tracks, toggle play with bottom-left tile, use next bottom tiles for restart/tempo. Original accent, division and local-time editing retained.
- MEMBRANE: strike or drag within the field; top six materials, repeat the selected material to change strike/rub; left/right edges enter tension/pin gestures. Bottom strip panics.
- XENOBIO: choose scene and interact with the ecology; lower controls feed, attract, disturb, reset and panic. Autonomous generation begins on explicit instrument selection or scene reset.
- SPECTRAL: hold the left XY pad; right columns adjust pitch and level. Original RadioSurface kernel, bridge and modeled worker/blackout remain unchanged. Default local; no RF or real auxiliary device.

Keyboard: 1–5 select, P cycles factory preset (not Spectral), R toggles modeled auxiliary/local, B modeled blackout/auxiliary, M or Escape panic, S/L save/load a single versioned JSON preset, K start/stop a bounded two-minute digital stereo WAV capture, Q quit. Presets store phase patch/XY/topology flags, grid scene/tempo/masks/accent/ratios/rules/time fields, membrane material and bio scene. They do NOT store sounding voices, live loops, membrane preparation, ecology state or worker enable; loaded presets start silent. Select the bio scene to resume after a panic. Switching and loading stop current sound, not seamless morphs. Keep output volume low initially.

## Ownership and limits

One desktop producer owns all engine/control/render state. A fixed 32-event queue retains presses/releases and coalesces consecutive moves; overflow, invalid contact, STOP and focus loss cancel. Controls apply on a 128-sample block boundary (5.333 ms); SDL queued audio holds at most four blocks, and panic/switch clears the queue when the native emergency generation changes. This is not a measured touch-to-speaker latency or hardware mute guarantee. Source mono is duplicated unchanged into both stereo channels, not independent stereo synthesis. All five engines share a native library; desktop-only Spectral framebuffer scratch is 153600 B, not an ESP32 memory recommendation. Actual independent voice models remain donor-owned. External MIDI, independent stereo synthesis, full-state presets, real worker transport, target RAM/IRAM budgets and physical timing are not implemented/qualified here.

## Native qualification

From repository root:

    cmake -S applications/playable-001 -B build-playable -DCMAKE_BUILD_TYPE=Release
    cmake --build build-playable --config Release --parallel 2
    ctest --test-dir build-playable -C Release --output-on-failure
    python applications/playable-001/qualify.py build-playable/libplayable.so media
    python applications/playable-001/player.py --library build-playable/libplayable.so --smoke

On Windows use build-playable/Release/playable.dll instead. Run the last command without --smoke to play. Smoke uses actual SDL dummy video/audio and scripted input, not a physical audio endpoint or foreground human test. The qualification script emits 25 stereo WAV and actual PPM screen captures, repeats each PCM hash, tests state validation, lifecycle/queue pressure and modeled worker loss/recovery. Stress renders 60 s per engine with display updates and checks ordinary C++ new/new[] after initialization. Timing is host-only, not hard real time. No embedded build is affected; #63/#64, eleven cache edges/profile, ordinary real-clock FAIL, prior HYBRID timing failures and physical HOLD remain separate. Package runtime/notices are inherited from the exact #62 engineering artifact; distribution/rights and independent admission remain HOLD.
