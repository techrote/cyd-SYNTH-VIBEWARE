# INSTRUMENT-RENAISSANCE-001 — C lane evidence

Status: cloud-qualified successor prototypes; Draft/HOLD. This report binds to VIBEWARE commit [bc18aba95ad218b0f29620df7a2ecfd08c504b04](https://github.com/techrote/cyd-SYNTH-VIBEWARE/commit/bc18aba95ad218b0f29620df7a2ecfd08c504b04), observed 1 December 2026. Later GLYPH visual fixes require their own qualification. No mainline merge, flashing, hardware execution or physical acceptance is asserted.

## Implemented instrument depth

**MEMBRANE prepared surface:** single-contact gestures beginning at the left cyan edge stretch tension and modal anisotropy; gestures beginning at the right amber edge place up to three persistent spatial damping pins. The existing sixteen modes drive PCM and signed displacement graphics. Modal poles interpolate over 256 samples; no coefficient trigonometry enters the sample loop. Material selection resets preparation; panic silences and requires release while retaining preparation. All twelve previous STRIKE/RUB exact PCM hashes remain gates. This remains an expressive modal approximation, not a finite-element material prediction.

**PHOSPHOR optical cavities:** a 500-byte packed wall mask and 4,000-byte previous-state plane add persistent reflective boundaries and delayed optical feedback. Left-edge strokes draw walls; right-edge strokes erase; subsequent ordinary strokes inject light. Bounded nearest-cell rays prevent field transport through the wall geometry. Optical gradients and temporal changes, alongside population, control the existing four voices and visible growth/decay colors. Empty geometry remains silent. Clear resets geometry and restores the original path; panic preserves the field while muting. All field work stays on the visual owner; the existing split/mailbox/audio-owner contracts remain intact.

Recommend both for the Draft/HOLD cumulative population. PHOSPHOR's negative-echo **Glacial and Verdure cavity regimes remain LAB**: bounded clipped optical instability is intentional, but its musical and visual usefulness requires owner assessment. No separate optional optimization was added after successful qualification.

## Exact source custody

The original local MEMBRANE checkpoint was lost when the executor became unavailable. Source was reconstructed from recorded edits against preserved #40 originals and then independently rerun by hosted CI. The following immutable rescue commits and blobs identify the recovered implementations; hosted execution below is the authoritative fresh evidence.

| Item | Exact Git identity |
|---|---|
| MEMBRANE detached rescue commit | `3cdf4cb24f646be86161fbf66c713417a5169721` |
| MEMBRANE core / new fixture | `7aadb807714888d83849efe09c2de209854f90e6` / `4b9abd1b1113d646131b727997d419b50d3d524b` |
| MEMBRANE desktop | `10e9a46cb73fce0807e8831c329f47f68c2a29e0` |
| PHOSPHOR detached rescue commit | `eb22c035a5a29061b24a7e082cf616ad55b36455` |
| PHOSPHOR core / new fixture | `ea12d14a24e0ccc2f87aeca2e73d63b4c153747b` / `6b76f65d71107224370211cd26be9aa2c5dc7b2f` |
| PHOSPHOR desktop | `e9be3488a4e50a99106cb8d2eeb65a3e35816c55` |
| PHOSPHOR workflow | `c477b295746c5b6dbf8d69605b621e5868533dd4` |
| Foundry delivery workflow | `b6a7272a101e9dfb14f84951e041607d8f04c1dc` |

The listed core, fixture, desktop and workflow blobs were checked against the local clean checkout of bc18aba. The donor #40 reference was not moved by this lane. Parent-owned MEMBRANE workflow `33832880bf997bc7f7a621fc7a1674ab8a7dcaec` and extracted verifier `f55e8fc949a17efd9ef0d8ebd04eeeb9b4c66c63` were reviewed without changes; their retained-source, replay, Windows and target gates passed.

## Fresh hosted qualification

All jobs below finished SUCCESS at bc18aba. Full job logs were read, rather than inferring success from source or workflow presence.

| Candidate | Run and jobs | Static target RAM / flash | Windows artifact / target receipt artifact |
|---|---|---:|---|
| MEMBRANE | [46545958329](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958329); target 142296611322, Windows 142296611616 | 28,812 / 347,689 B | 15438294187 / 15438622990 |
| PHOSPHOR | [46545958233](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958233); target 142296611023, Windows 142296611342 | 54,432 / 360,533 B | 15437893973 / 15437469134 |
| MORPHOGEN | [46545958425](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958425); target 142296612832, Windows 142296612674 | 45,968 / 335,165 B | 15437498927 / 15437798483 |
| GLYPH | [46545958425](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958425); target 142296612925, Windows 142296613011 | 35,192 / 337,293 B | 15437693782 / 15439326158 |

Target capacities reported by PlatformIO were 327,680 bytes RAM and 3,145,728 bytes application flash. These are actual compile/link size reports, **not runtime heap, task stack high-water or deadline measurements**. Receipt artifacts contain maps/source/toolchain information and ELF digests; the workflow does not publish firmware images.

**MEMBRANE:** GCC and Clang ASan/UBSan preserved six STRIKE plus six RUB signatures. New qualification passed twelve prepared scenes, 1,728,000 exact partitioned PCM comparisons and 30 simulated seconds of extreme preparation, with causality, malformed input, reset, lease and panic assertions. Host Engine/Panel/Board sizes were 648/1,112/1,808 bytes. Windows extracted-source clean rebuild and media comparison passed. Six STRIKE/PREPARED/RUB graphical witnesses across packaged and rebuilt evaluators all reported zero post-panic nonzero samples.

**PHOSPHOR:** new GCC, Clang ASan/UBSan and Windows fixture passed six cavities, 864,000 exact reference/split PCM comparisons and 20,736,000 exact RGB565 comparisons. Matched geometry ablation produced 490,282 differing PCM samples and 276,030 differing field values; closed-cavity escape summed to zero versus 9,002,944 in the free case. Thirty simulated seconds of saturation stress passed. Existing split fixture also retained 1,152,000 PCM comparisons, 110,592,000 RGB565 comparisons, 200,000 concurrent publications and coalesced panic/restart gates. Host Engine/Split/BoardSession sizes were 12,632/12,800/25,504 bytes. Fifteen exact extracted source identities passed. Original and extracted cavity SDL witnesses reported valid geometry, actual renderer readback, release and silence; legacy graphical smoke also passed.

**New foundry delivery:** both Windows packages used exact `git archive` source, Git-blob identity receipts, manifest verification, extracted replay/media comparison and a clean rebuild from extracted source. Original/extracted/rebuilt SDL smokes used the Windows video driver and a system-only PATH; each exercised actual core PCM and renderer readback, with zero post-panic nonzero samples. SDL2/transitive runtime DLLs and available package notices were collected and dependencies checked. Replay and session fixtures passed all three build/package stages. Both actual classic ESP32 digital profiles compiled and linked. MORPHOGEN and GLYPH source/core work belongs to lane B; this lane authored and triaged delivery qualification only.

No actual C-family regression or delivery failure remained at bc18aba. Existing gates were retained, including previous raw-source, old audio hashes, board/session and target checks.

## Independent generated-media custody and review

The earlier fresh PHOSPHOR artifact at source `e04ed20b12d5de9c3701ae0d2b4f11584a04d685`, artifact 15438072837 from [run 46544781702](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46544781702), was downloaded and independently examined. Its outer SHA-256 was `08516695dbdb7eabd3256ba3f217a4983d534b99f0cd3bcab18c2edd32b3bfe9`, matching the upload log. Both ZIP CRC checks and all 64 inner manifest file digests passed; its core was exactly `ea12d14a24e0ccc2f87aeca2e73d63b4c153747b`, unchanged at bc18aba.

The six actual 320×240 cavity PPMs were viewed together. Each shows the persistent chamber and seed trace; colors distinguish the six regimes, and the two negative-echo scenes show conspicuous spatial fragmentation. These are observations about generated pixels, not LCD appearance. Six associated WAVs were present and manifest-verified; no speaker, acoustic preference or human audition claim is made. The twelve prepared MEMBRANE WAV/frame pairs are exercised and preserved by its hosted package gates.

## CYD-VISI0NS read-only review

Reviewed exact public-source checkout [92201346f578607934c5347b536fc43f7e2f2728](https://github.com/techrote/CYD-VISI0NS/tree/92201346f578607934c5347b536fc43f7e2f2728), including README, roadmap, qualification contract, notice, and the following implementation contracts. The checkout was clean. Pre-existing local `visual-qa-c/source-binding.json` identifies the same pin; those other-project receipts are not presented as new VIBEWARE execution.

| Inspected design | Transferable lesson for VIBEWARE |
|---|---|
| [Packed semantic masks](https://github.com/techrote/CYD-VISI0NS/blob/92201346f578607934c5347b536fc43f7e2f2728/experiments/physical-envelope-001/src/mask_kernels.h) | Store interaction meaning compactly and expand only while rendering; a packed mask does not itself reduce LCD wire traffic. PHOSPHOR's independently written 500-byte wall map follows this appropriate representation. |
| [Compositor reference contracts](https://github.com/techrote/CYD-VISI0NS/blob/92201346f578607934c5347b536fc43f7e2f2728/experiments/physical-envelope-001/src/composite_kernels.h) | Specify rounding, aliasing and bounds, and compare optimized pixels against an exact scalar path. |
| [Two-tile ownership scheduler](https://github.com/techrote/CYD-VISI0NS/blob/92201346f578607934c5347b536fc43f7e2f2728/experiments/physical-envelope-001/src/vcr_pipeline.h) | DMA buffers remain borrowed until drained; immutable sources and disjoint worker destinations need explicit join boundaries. This is a future target review idea, not a reason to share audio ownership with LCD work. |
| [Prepared optical fields](https://github.com/techrote/CYD-VISI0NS/blob/92201346f578607934c5347b536fc43f7e2f2728/experiments/physical-envelope-001/src/oil_flow.h) and [integer kernels](https://github.com/techrote/CYD-VISI0NS/blob/92201346f578607934c5347b536fc43f7e2f2728/experiments/physical-envelope-001/src/oil_flow.cpp) | Low-resolution continuous fields, LUTs and incremental row interpolation can serve richer output. Exact and deliberately approximate modes need separate quality evidence. |

**No VISI0NS code, assets, benchmark results or dependency was imported.** Its notice attributes donor panel configuration and declares external LovyanGFX licensing; the review does not assert a blanket license for reuse. Historical donor hardware numbers were not adopted as VIBEWARE performance. A proposed PHOSPHOR ray arithmetic optimization was left out after an arithmetic-only study because fresh qualified code was the priority.

## Owner assessment and remaining gates

MEMBRANE first gesture: strike the center. Explore stretch from the cyan edge, place a pin from amber, compare decay and rub across the pin. Stress by alternating extreme stretches and overwriting three pins, then panic. Judge later sound continuity, useful material change, edge accessibility, gesture accuracy, image coherence and glitches.

PHOSPHOR first gesture: select a top scene and paint a bright arc. Explore a closed chamber, excite its interior, erase a gap, then compare positive and negative echo. Stress dense boundary drawing/erasing while switching scenes and drag into Panic. Judge later whether geometry produces useful sound changes, practical edge gestures, coherent image/sound, response and glitches.

All target profiles remain digital-only: PCM computation and touchscreen/display adapters, with no GPIO26/DAC/I2S/amp output enabled. Audio endpoint lifecycle/ISR safety and all physical acoustic, touch, LCD, frame-cadence, RF, thermal, heap/stack and stability assessment remain separate owner gates. No flashing or hardware acceptance follows from this report.
