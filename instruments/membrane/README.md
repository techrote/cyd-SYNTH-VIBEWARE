# MEMBRANE — touch-excited modal surface (M1)

Draft/HOLD, issue #28. Original TOUCH instrument; not an FM-1 port or a full finite-difference membrane simulation. A rectangular fixed-edge modal approximation with 16 damped modes (4×4), spatial excitation and an off-centre virtual pickup. Six authored materials alter fundamental frequency, aspect-dependent mode ratios, damping and pickup position. Strike and drag excite different spatial combinations; stationary contact does not retrigger. The panel displays a signed displacement field derived from the same modal states as the audio, not a separate decorative oscillator. Audio is 24 kHz mono, 16-bit PCM, nominal digital ceiling 0.72 full scale.

## Controls

- Tap or drag inside the central membrane, changing location and gesture displacement to excite different modes. Lift to let the surface ring out.
- Top six cells, left to right: Skin (95 Hz), Bronze (145 Hz), Glass (260 Hz), Wood (118 Hz), Silk (65 Hz), Tension (205 Hz). Selecting a different material clears the previous surface and selects STRIKE; lift before playing it. Tap the already-selected material to toggle RUB/STRIKE. Cyan selection means RUB: hold or drag to sustain resonant friction-like excitation, lift to stop the excitation and let the resonances decay. The desktop title states the active mode.
- Bottom red strip or Escape is panic. On desktop Q quits. Focus loss clears the desktop audio queue and panics; a valid release is required before a new strike. Single contact only, no pressure or multitouch assumption.
- Native SDL candidate window uses 2× nearest-neighbour 320×240 geometry. Dummy-audio smoke (--smoke and --rub-smoke) uses synthetic SDL mouse events, actual renderer readback and real core PCM; no speaker or physical touch claim.
- Target is digital-only: LCD/touch and PCM calculation, no GPIO26/DAC/I2S/amp activation. Do not flash or install. Physical board ID/calibration/backup and independent qualification remain separate owner gates.

## Reproduce local author tests

From instruments/membrane, with output directories created first:

    mkdir -p gcc-media clang-media
    g++ -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -Werror replay.cpp -o replay-gcc
    ./replay-gcc gcc-media
    g++ -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -Werror board_test.cpp -o board-gcc
    ./board-gcc
    clang++ -std=c++17 -O1 -g -ffp-contract=off -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all replay.cpp -o replay-clang
    ./replay-clang clang-media
    clang++ -std=c++17 -O1 -g -ffp-contract=off -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all board_test.cpp -o board-clang
    ./board-clang
    diff -qr gcc-media clang-media

Native SDK candidate (SDL2 development headers/libraries required): g++ -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -Werror desktop.cpp $(sdl2-config --cflags --libs) -o MEMBRANE; ./MEMBRANE --smoke runs a graphical/dummy-audio fixture, not physical execution. Hosted Windows recipe in touch-membrane.yml builds the same source, packages DLLs/notices, verifies exact source bytes and executes the extracted candidate.

Target compile-only: pio run -e cyd-membrane-digital (PlatformIO 6.1.18). Do not run upload. Target job retains map, ELF digest and dependency/notice receipts, no installable image.

## Executed 28 November 2026

Base main bf08fb5a38a7fa692026af3bfb08943fb72506ef. Fresh GCC release and Clang ASan/UBSan replay and board fixtures all PASS (4/4). Exact source blobs: core.hpp 386b3e27eb9041302a85d27718010aa1bfb3272e; replay.cpp e39473f9565101f4ce4fe423208c37d4b99fec28; board.hpp 8d75683587a4790ea94e9c9621596289aa056885; board_test.cpp 551386cbd2be56c65516013bb163d178968703f5. Each replay: six distinct 4-second WAVs, 576000 exact split-block PCM comparisons, 460800 checked RGB565 pixels, 23936 different PCM samples of 24000 for distinct strike locations, 30 seconds repeated maximum-rate motion stress, loss/lease/rearm/panic/bounds tests. Six WAVs and six actual-core PPMs byte-identical between compilers. Scene peak PCM counts: Skin 7462, Bronze 4427, Glass 4910, Wood 4088, Silk 3758, Tension 7417. Actual host sizeof Engine 344 B, Panel 1080 B (capture has additional temporary basis arrays); Board 1472 B. Board fixture per compiler: 57 completed frames, 4449280 exact pixel comparisons including partial frame, 96000 paired PCM samples (95570 nonzero), at most one capture/strip/label operation per service, late/invalid/backwards clock cancellation and failed-strip refusal. Synthetic 1 ms service cadence; not measured LCD, device CPU, physical latency or audio deadline evidence.

SDL2 runtime present locally, development headers unavailable; direct retrieval blocked by DNS/package access. Actual native SDL build/run NOT RUN locally. Windows graphical/package, ESP32 compile/link, virtual target and independent QA NOT RUN at publication; physical BLOCKED. The desktop source is a candidate, not a qualified executable. Target profile has no actual sound output; P16 shared ISR detach/transitive safety HOLD unchanged.

## Provenance and safety

Original implementation: no code from external reference repositories adopted. Read-only Diviner main 7b1b37eec6ac126f334a0b008d91135071ea60fa (platformio.ini, hal_cyd.cpp), Diviner #8 candidate 52f96340bc9ce9821ee26516149c056186472abe and #8 physical evidence on programme issue 8; hardware candidate constants independently expressed, not proof of this board revision. CYD-MHAC #2 6db2b302034d4253d7f1f115de7e41b923560449 audio-021 modal-cost and #4 dbbb9eec2ce71efdd526be5c68db5590abe91e1f visual-001 reviewed as design/measurement inspiration only. No upstream writes or asserted external reuse rights. Same-repo PHOSPHOR 287e1054f89fc62c01c8645ee051a7de92a57d34 confirmed candidate GPIO, calibration/orientation, pinned toolchain and bounded strip pattern; new target adapter independently expressed. External library use limited to declared SDL2/LovyanGFX/XPT2046 dependencies; inspect/retain actual resolved package notices and rights before distribution. No repository-wide license asserted.

Next: close exact-head hosted Windows and target gates, correct actual failures, then independent QA. PHOSPHOR remains separate active HOLD while PLATFORM #16 resolves actual audio driver detach and transitive ISR safety. No third TOUCH WIP or hardware audio adoption before those gates.

## M2 successor

See [M2.md](M2.md) for the optional sustained-contact instrument, exact M1R author qualification pin, native comparisons and new qualification limits. The original six STRIKE specimens are retained; six Rub- WAVs and six Rub- PPMs add stationary hold, moving contact and release examples. No pressure, multitouch, hardware audio or install approval is implied.

## M2R2 numerical correction (29 November 2026)

Freeze all 2,368 binary32 touch basis and modal coefficient values from the exact M2R native GCC 14.2 noncontracted baseline. The table is 9,472 bytes of constant data (target placement and footprint pending actual build); no extra per-instance state. No audio callback trig or new allocations. Visual snapshot trig is unchanged. Preserve original 12 exact PCM regression hashes and existing assertions, require noncontracted arithmetic in supported builds, and retain QA026 adverse Windows evidence (3,436/1,152,000 PCM samples differ, max 1 LSB). Fresh GCC/Clang and GCC forced-FMA native runs each reproduce all 24 original native media byte-for-byte. Windows, target and independent successor qualification pending. No tolerance waiver or physical clearance.


## Renaissance prepared surface

The successor adds two persistent, single-contact preparation gestures. The unprepared STRIKE/RUB DSP retains all twelve original PCM hash gates.

- **Left cyan grip → stretch:** start inside the leftmost 12 pixels of the central surface, then drag anywhere across it. Vertical position controls tension; horizontal travel makes the two modal axes unequal. Release preserves the stretch. The sparse grid shows the resulting anisotropy. Existing modal poles interpolate over 256 samples; no coefficient trigonometry runs per audio sample.
- **Right amber grip → pin:** start inside the rightmost 12 pixels, drag a damping pin onto the sheet and release. Up to three pins persist; the next gesture replaces the oldest. Their positions damp each mode according to that mode's displacement at the pin. Yellow crosses show the actual prepared points. Strike or rub the surface again to explore the altered resonances.
- A fresh material selection clears preparation. Selecting the current material also toggles STRIKE/RUB as before. Panic clears sounding state and requires release; it retains the preparation for recovery.

The material model remains a bounded sixteen-mode instrument, not a physical finite-element prediction. Stretch uses a normalized small-angle pole rotation; it is an expressive approximation. No physical sound or touch assessment is inferred.

Run the existing replay and board fixtures, then build `renaissance_test.cpp` with the same strict C++17 floating-point flags and pass an output directory. It generates twelve six-second prepared WAVs with paired 320×240 frames, checks exact block partitioning, material/pin/stretch causality, bounds, reset/lease/panic and thirty seconds of extreme preparation. Desktop `--prepare-smoke` exercises the same edge-origin gestures through SDL events and verifies prepared state, renderer readback and post-panic silence. Compile/link and actual graphical execution are separate gates; these instructions alone do not imply their success.

**First gesture:** strike near the centre. **Explore:** stretch from the cyan edge; strike again; drag a pin inward from the amber edge; compare the decay; switch to RUB and move across a pin. **Stress:** alternate extreme stretches and overwrite all three pins while repeatedly striking, then panic. **Judge later on CYD:** sound continuity, useful timbral change, ease of reaching the edge grips, gesture accuracy, image coherence and any audio/display glitches. Physical results remain NOT RUN.
