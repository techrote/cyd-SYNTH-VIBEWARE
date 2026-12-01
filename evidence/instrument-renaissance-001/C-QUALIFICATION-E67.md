# C lane qualification supplement — e67d2178

All eight C-family/foundry Windows and target jobs completed SUCCESS at [e67d2178d50d517ed583ecdc41892368c2a97952](https://github.com/techrote/cyd-SYNTH-VIBEWARE/commit/e67d2178d50d517ed583ecdc41892368c2a97952). This supplements the earlier C report, immutable blob `02d66327c3cb6188f0e21a1d979d8b9359eb674a`. It qualifies the named source checkpoint; later unrelated changes are not implicitly covered.

## Independent GLYPH repair review

Reviewed lane B's detached commit `18d56a46ea799b7f31b68f45d5dd6981108fcff8`, then verified the final e67 tree contains the same core `8970f3bd294be6ebd74441008726ffb0f52a9fe5` and replay fixture `ee9541299167315c71105220be8158558b4d9320`.

The production delta is confined to `Panel::segment`: each row receives the clipped span covered by the continuous line, resolving gaps caused by taking only one x sample per row. Endpoints are ordered in y, zero-height segments are handled explicitly, interpolated numerators stay nonnegative for engine-bounded points, and the final loop is clipped to the 320-pixel row. No synthesis or generative geometry code changed.

The added test uses an independent integer centreline walk for seven horizontal, positive/negative shallow, steep, vertical and degenerate cases. It checks reversed endpoints, four- and seven-row partitions, reverse row order and strip guards. Existing replay/session assertions remain intact. B reported the original renderer fails the new centreline test; the final Windows job independently passed the revised replay three times through original, extracted and clean-rebuilt source stages.

Independently viewed all six actual generated PPMs from `/tmp/cyd-foundry-evidence/glyph-fixed`. The shallow arcs, crossings, diamond/star and zigzag paths read as continuous geometry. Independent byte comparison against the preceding generated cohort confirmed all six WAVs unchanged. Changed image pixels were Orbits 1,780; Crossing 2,619; Braids 2,160; Sigils 2,293; Rain 2,277; Palimpsest 1,889. These are generated-media observations, not LCD or acoustic assessment.

## Exact-checkpoint jobs and artifacts

Full completed-job logs were read. Every row below is SUCCESS; the initial MEMBRANE Windows delay was runner queueing and did not require source repair.

| Instrument | Run | Target / Windows jobs | Target receipts / Windows artifact |
|---|---|---|---|
| MEMBRANE | [46547157484](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46547157484) | 142300821828 / 142300822293 | 15440310138 / 15439851687 |
| PHOSPHOR | [46547157229](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46547157229) | 142300821224 / 142300820769 | 15440335036 / 15439675685 |
| MORPHOGEN | [46547157247](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46547157247) | 142300820550 / 142300821077 | 15439506100 / 15439580894 |
| GLYPH | [46547157247](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46547157247) | 142300821156 / 142300821155 | 15439855457 / 15439700482 |

MEMBRANE repeated twelve prepared-scene gates and 1,728,000 exact partitioned PCM comparisons under GCC and Clang sanitizer execution. Clean extracted Windows rebuild explicitly bound to e67d2178; all six STRIKE/PREPARED/RUB graphical witnesses had zero post-panic nonzero samples.

PHOSPHOR repeated six cavities, 864,000 exact split PCM comparisons, 20,736,000 exact pixels, matched topology ablation and 30-second stress, alongside its original regression/session/owner gates. Its original and extracted cavity graphical witnesses reported actual readback, valid geometry, release and quiet state.

Both foundry packages repeated exact archive/source/manifest verification, media replay comparison, clean extracted-source rebuild, original/extracted/rebuilt actual Windows graphical smoke and system-only PATH checks. All six foundry graphical witnesses had zero post-panic nonzero samples. GLYPH's new replay media hash was `2174538144913113430`; MORPHOGEN retained `12529453366839772468`.

## Target resource results and retained boundaries

| Instrument | Target static RAM | Target application flash |
|---|---:|---:|
| MEMBRANE | 28,812 B | 347,689 B |
| PHOSPHOR | 54,432 B | 360,533 B |
| MORPHOGEN | 45,968 B | 335,165 B |
| GLYPH | 35,192 B | 337,321 B |

GLYPH's repair adds 28 flash bytes compared with bc18aba; reported static RAM is unchanged. These figures come from actual compile/link reports, not runtime heap, stack high-water, CPU occupancy or physical timing. Target artifacts retain map/source/toolchain receipts and ELF hashes, not firmware images.

The final e67 tree preserves the earlier MEMBRANE and PHOSPHOR core/fixture identities, PHOSPHOR workflow `c477b295746c5b6dbf8d69605b621e5868533dd4`, and foundry workflow `b6a7272a101e9dfb14f84951e041607d8f04c1dc`. No optional C-lane source changes were made after qualification.

Draft/HOLD remains in force. No physical board was used; GPIO26/DAC/I2S/amp output remains disabled in these digital target profiles. No physical sound, touch, LCD appearance/cadence, latency, runtime memory, stability, flash success or hardware acceptance is claimed. The separate speech-engine correction and nine-profile batch are root-owned evidence.
