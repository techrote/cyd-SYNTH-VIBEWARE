# VIBEWARE PLAYABLE-001 — native application / Draft HOLD

This is a desktop-only convergence on published donor head 2caf7e1db461759be9ed99d0a8ef76f1ec23f184 (#62). It does not compose or activate the withheld PLATFORM cumulative runtime. Existing donor files remain unchanged, not forked; see DONORS.txt. MEMBRANE has one authenticated build-local compatibility adaptation: its original bounded material-selector expression is explicitly converted to unsigned to satisfy MSVC C4267 under /W4 /WX. CMake checks both the original and generated SHA256; no DSP arithmetic or table change. No physical board, firmware, SDK or mainline changes.

## Play

Windows engineering ZIP (when built): extract all files to one directory, double click **Start VIBEWARE.cmd**. No installed compiler or Python is intended. Linux: configure and build below; install the SDL2 runtime if absent. The 640x480 desktop window is a 2x view of the actual 320x240 RGB565 surface. The seven top touch regions select PHASE, GRID, MEMB, BIO, SPEC, MIX or STOP; a confirmed release is required after STOP or switching while held. The original instrument panel occupies the remaining 214 lines, with its coordinates mapped back to the exact donor surface.

- PHASESPACE: hold and move in the main XY field; bottom six patch tiles, Q quantize, M modulation, R gesture-loop controls, panic at far right. The lettered bottom tiles are donor touch controls, not keyboard shortcuts.
- CHRONOGRID: select scene at top of instrument panel, paint the four tracks, toggle play with bottom-left tile, use next bottom tiles for restart/tempo. Original accent, division and local-time editing retained.
- MEMBRANE: strike or drag within the field; top six materials, repeat the selected material to change strike/rub; left/right edges enter tension/pin gestures. Bottom strip panics.
- XENOBIO: choose scene and interact with the ecology; lower controls feed, attract, disturb, reset and panic. Autonomous generation begins on explicit instrument selection or scene reset.
- SPECTRAL: hold the left XY pad; right columns adjust pitch and level. Original RadioSurface kernel, bridge and modeled worker/blackout remain unchanged. Default local; no RF or real auxiliary device.

Keyboard: 1–5 select, P cycles factory preset (not Spectral), R toggles modeled auxiliary/local, B modeled blackout/auxiliary, M or Escape panic, S/L save/load the current versioned JSON preset slot, K start/stop a bounded two-minute digital stereo WAV capture, Q quit. Presets store phase patch/XY/topology flags, grid scene/tempo/masks/accent/ratios/rules/time fields, membrane material and bio scene. They do NOT store sounding voices, live loops, membrane preparation, ecology state or worker enable; loaded presets start silent. Select the bio scene to resume after a panic. Switching and loading stop current sound, not seamless morphs. Keep output volume low initially.

## Ownership and limits

One desktop producer owns all engine/control/render state. A fixed 32-event queue retains presses/releases and coalesces consecutive moves; overflow, invalid contact, STOP and focus loss cancel. Controls apply on a 128-sample block boundary (5.333 ms); SDL queued audio holds at most four blocks, and panic/switch clears the queue when the native emergency generation changes. This is not a measured touch-to-speaker latency or hardware mute guarantee. Default dry unity duplicates source mono unchanged; optional stereo delay processing is described below. This is not independent stereo synthesis. All five engines share a native library; desktop-only Spectral framebuffer scratch is 153600 B, not an ESP32 memory recommendation. Actual independent voice models remain donor-owned. External MIDI, independent stereo synthesis, full-state presets, real worker transport, target RAM/IRAM budgets and physical timing are not implemented/qualified here.

## Native qualification

From repository root:

    cmake -S applications/playable-001 -B build-playable -DCMAKE_BUILD_TYPE=Release
    cmake --build build-playable --config Release --parallel 2
    ctest --test-dir build-playable -C Release --output-on-failure
    python applications/playable-001/qualify.py build-playable/libplayable.so media
    python applications/playable-001/player.py --library build-playable/libplayable.so --smoke

On Windows use build-playable/Release/playable.dll instead. Run the last command without --smoke to play. Smoke uses actual SDL dummy video/audio and scripted input, not a physical audio endpoint or foreground human test. The qualification script emits 25 stereo WAV and actual PPM screen captures, repeats each PCM hash, tests state validation, lifecycle/queue pressure and modeled worker loss/recovery. Stress renders 60 s per engine with display updates and checks ordinary C++ new/new[] after initialization. Timing is host-only, not hard real time. No embedded build is affected; #63/#64, eleven cache edges/profile, ordinary real-clock FAIL, prior HYBRID timing failures and physical HOLD remain separate. Package runtime/notices are inherited from the exact #62 engineering artifact; distribution/rights and independent admission remain HOLD.

## PLAYABLE PERFORMANCE 002

The shared header now contains five instrument tabs, MIX, and STOP. The MIX page retains the current engine while releasing any held performance contact; autonomous rhythms/ecologies continue. Select DRY, WIDE (3.04/5.71 ms stereo delay), ECHO (120/180 ms cross-feedback delay), or SPACE (71.79/105.79 ms spatial cross-delay, not convolution reverb). Drag MASTER LEVEL (0–100%), EFFECT MIX (0–100%), and FEEDBACK (0–60%). Dragging is latched to the initial slider. All modes use the real donor PCM; default dry unity output preserves existing PCM exactly. Gain, wet and feedback are smoothed; effect changes ramp wet to zero, clear history, and fade back in. Feedback uses a bounded normalized crossmix. Panic clears history and mutes output until explicit fresh performance contact, instrument selection or preset load. Underlying instruments are mono; the optional stereo effect produces different channels, not independently synthesized stereo voices. Additional fixed desktop delay storage: 32768 bytes. No target activation or target memory qualification.

Keyboard additions: X opens/closes MIX, F cycles effects, minus/equal adjust master level, brackets adjust wet mix. F1–F4 select four separate preset slots; S/L save/load that slot. Version 2 JSON contains the original validated 32-word state plus four mixer values; version 1 lists migrate to default dry unity. Presets never store sounding voices, delay history or enabled auxiliary workers. F5 cycles low/balanced/safe audio queue targets of 3/6/10 stereo blocks (16/32/53.3 ms nominal queued PCM, excluding device buffering and other latency); the default is balanced. `--latency low|balanced|safe` selects the startup profile. Queue service occurs before/after display presentation, with bounded event processing and throttled title updates. Intentional queue clears are counted separately from unplanned empty observations, which are not exact audio underrun counters. WAV capture is the generated digital mix, not the device output; a single bounded detached writer saves it atomically off the producer. A new recording is refused while saving. Closing retires the audio device before joining the writer.

`performance_qualify.py LIBRARY MEDIA_DIR` exercises 15 instrument/effect combinations and writes 60 seconds of actual stereo WAV auditions, screenshots, and a repeat-hash receipt. `player.py --smoke --latency safe --stall-ms 20` exercises a dummy queue with injected display-loop delays, not real-clock or physical evidence. The original dry qualification, donor verification and strict compiler gates remain mandatory. Independent review and owner listening are still required.

## PLAYABLE POLYPHASE 003

Select POLY (or key 6) to play an eight-voice instrument built from eight independent, unchanged PHASESPACE engines. Each voice has the donor's tuned C Dorian pitch table, phase interactions and envelope; this is real polyphony, not parallel copies of a mono sample. The 18 pads cover C3 to F5; the two keyboard rows A S D F G H J K L and Q W E R T Y U I O map to the displayed low/high notes. Keyboard input is single-note per key, and the touchscreen supports NOTE, TRIAD, SEVENTH and OCTAVE shapes. Chords use in-range scale degrees only (no wrap above F5). HOLD sustains released keyboard and touch notes until toggled off; TONE adjusts the donor coupling/morph macro. Six donor patches appear at the top. More than eight requested notes selects the eight most recent pitches; displaced voices release over up to three 128-sample blocks before reuse, avoiding hard voice cuts. Fixed summation headroom; no allocation per block. Audio remains mono before the optional shared stereo mixer.

While POLYPHASE is selected, mapped note keys do not invoke their normal application shortcuts. Use Ctrl+S/L for presets, Ctrl+K recording, Ctrl+F effects, Ctrl+Q quit. X toggles MIX, Escape or M panics, F1–F5 and 1–6 retain their normal functions. The preset document version 3 adds validated patch/chord/tone settings, retaining migration from version 1 lists and version 2 documents. Sounding notes, sustain latches and delay history are never restored. Panic and selection suppress held notes until release. Focus restoration fences note keys during an 80 ms SDL resynchronization interval; key-state polling is release-only. A note pressed during this settling interval may require release and repress. No physical MIDI input, velocity sensitivity, arbitrary chromatic tuning or target activation is claimed. Fixed native voice storage is approximately 29 KiB on the Linux host, not an embedded memory measurement.

`polyphase_qualify.py LIBRARY MEDIA_DIR` renders six deterministic 6-second actual-polyphonic chord progressions (three with optional stereo processing). `playable-polyphase-test` exercises eight-voice allocation and bounded release, newest-note priority, range edges, touch slide, held-key suppression and a 30-second polyphonic stress workload. Prior dry/effect qualification remains unchanged. The 320×240 instrument header now has eight equal 40-pixel tabs; earlier screenshots change in the navigation strip, not in the donor panels. The desktop remains an engineering evaluator pending independent review and actual owner playback. No firmware or SDK changes.

## PLAYABLE POLYPHASE PERFORMANCE 004

POLYPHASE adds an optional block-bounded arpeggiator without changing its ordinary eight-voice mode. The lower performance strip cycles **ARP OFF / UP / DOWN / BOUNCE** on the left and provides a 60–240 BPM rate control on the right. The rate is interpreted as sixteenth-note steps against the 24 kHz sample clock; note changes are applied at the existing 128-sample audio-block boundary, so scheduling quantization is explicitly bounded by one block (5.333 ms) rather than claimed sample-accurate. Each step is gated for 75% of its duration. UP and DOWN traverse currently requested notes by pitch; BOUNCE traverses up and back without repeating the endpoints. Selection remains limited to the eight newest requested notes before arpeggiation, preserving the existing voice policy. At maximum rate the three-block donor release tail completes before the next gated note.

Touch controls are latched to the control selected on initial contact, so dragging from the ARP button into the BPM region cannot alter rate accidentally and vice versa. Dragging a played note into the lower strip releases that touch note before changing performance settings. Keyboard users can use **Ctrl+A** to cycle the arpeggiator and **Ctrl+, / Ctrl+.** to adjust BPM in 5 BPM increments while POLYPHASE is active. The global top STOP tab and Escape/M panic remain the safety controls; the old redundant POLYPHASE-local STOP label was replaced by the arpeggiator strip.

Preset document version 4 stores `patch/chord/tone/arp/bpm`. Version 3 Polyphase presets migrate to ARP OFF at 120 BPM, and versions 1–2 retain their prior migration behavior. Sounding notes, arpeggiator phase, voice-release tails and mixer delay history are not persisted. ARP OFF retains the prior rendering path: the six qualified POLYPHASE audition WAVs remain byte-identical. `arpeggio_qualify.py` adds six deterministic eight-second auditions spanning all three sequence directions, 90–220 BPM and dry/WIDE/ECHO/SPACE downstream mixes. This is a desktop musical-performance feature only; no MIDI clock, external sync, target memory/timing or physical CYD qualification is claimed.


### PLAYABLE-004 corrective ownership and save ordering

Performance-strip touch ownership now persists until release/panic/selection. A contact begun on ARP ignores vertical moves into TONE; a RATE contact updates BPM only while it remains in the lower strip and freezes when it leaves. Fresh TONE and note contacts are unchanged. Preset serialization is now an explicit control-ordering boundary: the native `vi_commit_controls` call drains only the existing bounded accepted touch-event queue before state is read, without rendering audio or advancing the DSP sample clock. This closes same-input-pump save races while preserving block-boundary DSP application for ordinary performance.


## PLAYABLE TOUCH PRESETS 005

The MIX page now exposes the four existing preset slots directly on the 320×240 surface. The bottom strip contains **1 / 2 / 3 / 4 / SAVE / LOAD** with the active slot highlighted. Slot selection is native application state. SAVE and LOAD are bounded one-shot UI commands emitted by the native surface and consumed by the desktop owner loop; target integrations can bind the same commands to an approved persistence backend later. Keyboard F1–F4 and S/L remain equivalent; F1–F4 updates the same native slot state used by the touchscreen highlight. The native layer never performs file I/O.

SAVE uses the existing explicit control-ordering boundary before serialization, so immediately preceding accepted touch controls are included without rendering an audio block or advancing sample time. LOAD retains existing validation, starts from a safe silent lifecycle, and never restores sounding voices, effect history or arpeggiator phase. Holding a preset-strip touch cannot drift into the mixer sliders because the native MIX-page lane is cleared on initial strip contact.


## PLAYABLE SYSTEM STATUS 006

The shared MIX tab now has a second touch page. Tap **MIX** once to open the mixer, tap the selected **MIX** tab again to open **SYS**, and tap **SYS** again to return to the current instrument. SYS is a compact 320×240 status surface, not a debug console: it shows the current instrument, output effect/peak, queued versus target audio blocks, selected LOW/BALANCED/SAFE host profile, unplanned empty-queue observations, intentional queue resets, native generation/event-overflow counters, modeled Spectral worker mode and local/remote/drop/refusal counters, plus recording state. Host counters are published to the native page at display cadence only and never participate in DSP decisions.

The SYS bottom strip provides two large live controls: **LATENCY** cycles the same low/balanced/safe queue profile as F5; **RECORD / STOP REC** controls the same bounded two-minute digital-mix WAV capture as Ctrl+K/K. Touch and keyboard use the same Player helpers. Recording remains off the audio producer when serialized: stopping capture hands one bounded buffer to the existing detached writer, and another recording is refused while that writer is busy. The status page does not claim actual device-buffer latency or underrun detection; queued blocks and empty observations have the same host-only meaning documented above. No system page state is persisted in presets and no target backend is activated.


### PLAYABLE-SYSTEM-006 corrective successor

SYSTEM numeric fields now render the full unsigned 32-bit decimal value rather than clamping at 999. Values are right-aligned inside the two-column layout with allocation-free fixed local buffers, so long-running FRAMES/EMPTY/RESETS/GEN/worker/event counters and peaks remain diagnostically meaningful through 4,294,967,295. Queue/target validation is unchanged.

Relative POLYPHASE keyboard performance commands are now explicit control-ordering barriers. Ctrl+A and Ctrl+,/Ctrl+. first drain already accepted bounded native touch controls, then read and modify ARP/BPM. This matches preset SAVE ordering, advances no DSP/sample clock, and prevents a same-pump touch RATE followed by relative keyboard tempo from applying against stale state.


## PLAYABLE FX PERFORMANCE 007

The shared MIX header now cycles **instrument → MIX → SYS → XY → instrument**. The new XY page is a large live-performance macro surface for the existing stereo processor. Horizontal position controls EFFECT MIX (0–100% wet); vertical position controls FEEDBACK (0–60%, high at the top). The current WET and FEEDBACK values are shown directly on the pad. The lower row provides DRY / WIDE / ECHO / SPACE selection, and the existing four preset slots plus SAVE / LOAD remain available at the bottom.

Touch ownership is explicit. A contact that begins in the XY pad owns wet/feedback until release, even if dragged over effect buttons or preset controls; values clamp at the pad edges. A contact that begins on an effect button may select that mode on press but cannot become an XY gesture when dragged upward. This prevents live cross-region surprises while retaining continuous two-dimensional gestures. The XY page changes only the already-qualified shared mixer settings; no new DSP algorithm or delay storage is introduced. Held keyboard-driven POLYPHASE voices and autonomous instruments continue through page navigation.

The existing SYSTEM page remains the second MIX-header tap, preserving its control path and diagnostics; XY is the third tap. `performance_xy_test.py` exercises actual Core+Player navigation, held POLYPHASE stereo sound, XY macro ownership, effect-button ownership and preset-slot access, and can export the native 320×240 RGB565-derived performance surface. Existing 52 WAVs and 54 inherited PPMs remain byte-identical in author local qualification; the XY page adds one new screenshot only.


## PLAYABLE FX GESTURE LOOP 008

The XY performance page adds a fixed-memory wet/feedback gesture looper. **REC** starts a fresh capture, sampling the current XY macro once every four 128-sample audio blocks (~46.875 Hz). Capacity is 256 points, so maximum capture is approximately 5.46 seconds with only 512 bytes of gesture storage. Tapping REC again closes the capture and immediately loops it; reaching capacity does the same automatically. **PLAY/STOP** toggles an existing loop and **CLEAR** erases it. Playback linearly interpolates between recorded points on each audio block before the already-qualified mixer smoothing, avoiding coarse 46.9 Hz parameter steps.

A manual XY touch stops playback immediately but retains the recorded gesture for later PLAY. Panic/instrument safety stops active recording/playback while retaining the recorded points; gesture state is deliberately not serialized in presets and therefore cannot silently re-arm on LOAD. The loop controls have their own latched touch lane and cannot become XY/effect/preset gestures when dragged. The feature changes wet/feedback settings only; it adds no oscillator, effect algorithm, delay buffer or heap allocation. `gesture_test.py` records a deterministic diamond, proves exact repeated macro cycles, held POLYPHASE stereo output, manual takeover, panic stop and deterministic WAV output.


## PLAYABLE FX GESTURE POLISH 009

The XY gesture looper now shows its recorded path and active playhead directly on the 320×240 pad. The path is rendered from the existing fixed 256-point store with no retained framebuffer or heap allocation. During playback the highlighted point follows the current loop position; while recording it follows the newest captured point.

A new leftmost loop control cycles **FREE / 1 BEAT / 2 BEAT / 4 BEAT**. Beat-synced capture uses the current POLYPHASE BPM (60–240) as the existing performance clock reference and automatically closes at the first capture interval that is not shorter than the requested beat duration; overshoot is less than one 512-sample capture interval (~21.33 ms). Four beats at the 60 BPM minimum require 188 points, safely below the unchanged 256-point capacity. FREE preserves the original ~5.46 s maximum and manual REC-to-close behavior. Sync mode, gesture points and playhead remain intentionally non-persistent across application restart/preset serialization.


### PLAYABLE-009 corrective clarification

The left sync selector is explicitly the **NEXT capture length**. An existing retained loop carries immutable recorded-length metadata until it is cleared or replaced, so selecting NEXT 2 BEAT cannot relabel a retained LOOP 1 BEAT. The XY header displays the retained loop's own FREE/1/2/4-beat metadata separately from the next-capture button. REC is an ordering boundary: it drains already accepted native performance controls before sampling POLYPHASE BPM, without rendering or advancing the DSP sample clock.

Recorded-path coordinates now use the inclusive rightmost pad pixel, so wet=100% remains visible. The live crosshair is drawn before the recorded path/playhead, preserving the highlighted playhead when the current live setting coincides with the recorded point. A one-point recording displays its first captured point immediately even though it is not yet a playable loop.


## PLAYABLE LIVE SCENE MORPH 011

The shared page cycle now adds **SCN** after XY: instrument → MIX → SYS → XY → SCN → instrument. SCN provides four fixed in-memory performance snapshots. Each snapshot captures the shared mixer MASTER LEVEL, effect mode, WET, FEEDBACK and POLYPHASE TONE only; it deliberately does not capture instrument selection, sounding notes, patch/chord/ARP/BPM, gesture automation, delay history or filesystem preset state.

The CAP row records slots 1–4. A and B rows select two valid snapshots, and the MORPH fader continuously interpolates volume, wet, feedback and tone. Effect mode switches at the 50% midpoint and then uses the existing mixer mode-change fade/clear/fade behavior rather than inventing an interpolated effect. Morph gestures advance no DSP/sample clock and do not silence held notes. Starting a morph manually stops active XY gesture playback while retaining that gesture for later replay, avoiding two concurrent writers to wet/feedback.

Scene snapshots use fixed native storage, are not serialized in preset JSON, and survive panic/instrument selection only for the current application process. Loading a preset does not silently apply or re-arm a scene. `scene_test.py` proves exact A/50%/B interpolation, invalid-slot refusal, zero control sample advance and continuing held POLYPHASE stereo audio.


### PLAYABLE-011 finite ordering/ownership correction

SCN CAP, A, B and MORPH are explicit native control-ordering boundaries: already accepted instrument touches are committed before scene state is captured or applied, without rendering an audio block or advancing the DSP sample clock. A valid scene application stops active XY automation only after the scene application succeeds; rejected A/B/MORPH operations leave retained gesture playback untouched. Relative factory-preset **P** likewise commits an earlier accepted touch selection before cycling the current preset on non-Spectral instruments.
