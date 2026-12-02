# HYBRID094 — CYD spectral surface (Draft/HOLD)

Lane-local single-owner adapter to the independently corrected Panel/Voice. No shared platform changes, GPIO, DAC, display bus, radio, ISR, or hardware activation. Inputs must already be calibrated to 320x240. All Surface calls run on a single producer owner; never call from a network or audio ISR. Platform must approve the actual scheduling and peripheral binding.

- Left 240x176: XY timbre/modulation. Right upper 80x88: pitch 45–180 Hz; lower 80x88: level 0–256. Bottom 32 rows mute; middle 32 rows show actual PCM. Touch region is latched; slider drag never starts a voice. Pad exit, invalid coordinate, explicit cancel or 30 ms contact loss mutes and requires observed release before rearm. Call contact(false,...) for observed no-contact.
- service(now) does one bounded spectral slice or publication step; no waiting/network. pcm(out) renders exactly 128 samples, and the returned View is a by-value frame snapshot. Caller must provide valid PCM storage and at least width*rows RGB565 elements for each 1–8 row raster call. Use one snapshot for a complete frame; retain each strip until transfer completion. No full framebuffer. 5120-byte 8-row strip. No assumption of physical deadlines or DMA capability.
- Target bench is serial-only and never activates DAC/display/radio. The scripted logical clock advances 21 x 250 us per block; actual operation duration is separately measured. This is a digital workload, not a real-time scheduler or actual touch/audio/display result.

## Reproduction

From this directory on Linux:

    g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic test.cpp -o test
    ./test panel.ppm
    g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic target/src/main.cpp -o bench
    ./bench

Clang also supported. Repeat test with -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie. Exact Panel PCM, strip partitions/canaries, lost contact/wrap/mute/rearm and invalid coordinate checks. Expected benchmark: six spectra, zero expired, 90 audible blocks, final silence, audio sum 376049251, video sum 23615729391. Native x64 Surface 2112 bytes, strip 5120 bytes; target object size pending actual target execution.

Compile-only: pio run -d target -e cyd-morph-surface-bench (PlatformIO 6.1.18, espressif32 6.10.0). Do not flash. No physical performance claim. Local remains default; prior radio candidate is separate, independent radio admission pending. Windows desktop GUI remains a separate qualification gate.
