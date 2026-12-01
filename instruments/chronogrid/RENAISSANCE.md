# CHRONOGRID — painted time [Draft/HOLD]

The four polymetric clocks now move through a painted time field. A slow cell advances its local clock at half speed, a fast cell at double speed, and a neutral cell at its original speed. The force applies while that cell is active; painting beneath the current playhead therefore bends an ongoing interval without resetting its fractional phase. Existing accents, follow/oppose rules, note masks and independent subdivisions still operate.

## First gesture

Start transport. Press a lane's lower-right subdivision number, drag into that lane's cells, then sweep along its upper part to paint a cyan fast channel. Repeat along the lower part for a magenta slow basin. A sweep through the middle erases the field. Release ends painting. An ordinary tap on the subdivision number still cycles it once; a painting drag does not change it.

## Explore

- Paint a slow basin on the tone lane while leaving drums neutral.
- Drag an upper fast channel through the kick lane to make its clock catch up.
- Combine time fields with follow/oppose rules: local timing and gate history interact.
- Erase a field through the middle of a lane; the clock keeps its fractional progress.

Cyan upper and magenta lower bars show the field. A white dot inside the active cell comes from the actual audio clock's fractional position. Scene recall clears time painting along with accents/rules. Panic, focus loss, heartbeat expiry and fresh-release behavior retain their existing semantics.

## Cloud qualification

GCC 14.2, strict warnings: original replay PASS (2,891,693 checks), new field test PASS (241,215 with media). The new test covers gestures and coherent exchange, reserved-state normalization, an independent per-sample clock integral, live field/tempo/subdivision changes, split-block PCM, headroom, panic and reset. The matched 9.6-second performances differ at 212,262/230,400 PCM samples and have different event totals. All 12 pre-existing replay WAVs regenerated from #40 remain byte-identical.

Clang 19 ASan/UBSan field test PASS (241,212 without media); LeakSanitizer disabled because container ptrace prevents it from executing. This is not physical timing or acoustic evidence. `renaissance_test.cpp OUTPUT_DIRECTORY` emits `time-field.wav`, `time-neutral.wav` and `time-field.ppm`.

Host sizes: Engine 184 B unchanged, Control 92 B, Surface 108 B, atomic Exchange 44 B. Four 32-bit field words hold all 64 two-bit cells. The sample loop adds one bounded integer lookup per track and doubles the denominator to represent half speed exactly. No allocation, framebuffer, network or PSRAM requirement added. Target deadlines/heap, actual touch and LCD behavior remain unqualified.

## Later owner assessment

Stress a dense pattern with alternating fast/slow cells, change subdivision, then panic. Judge whether clock relationships are legible, whether header-to-field dragging feels reliable on resistive touch, and whether sound remains continuous under display/input load. All physical observations are pending.
