# Existing-instrument Renaissance: cloud evidence at bc18aba9

Draft/HOLD. Reviewed 2026-12-01 by lane A from GitHub Actions metadata, decoded job logs, workflow source and target adapter source. This record concerns PHASESPACE, CHRONOGRID and XENOBIO only.

## Exact-source boundary

Qualified checkout: [`bc18aba95ad218b0f29620df7a2ecfd08c504b04`](https://github.com/techrote/cyd-SYNTH-VIBEWARE/commit/bc18aba95ad218b0f29620df7a2ecfd08c504b04); tree `592782f471e0f425e784a5c66940bf649b2d25af`. The inspected logs explicitly checkout and print this head, rather than a synthetic PR merge commit.

The three A-lane cores and added tests were reconstructed after the local executor failed, then incorporated through recovery parent `14ca43bf7676d0f799d7f862e5c28f8e07ce8ea2`. The hosted results below are fresh execution of the recovered source. They close the earlier gap between pre-failure local tests and exact published source. They do not certify later changed files or replace independent repository QA.

The [source comparison from e04ed20b to bc18aba9](https://github.com/techrote/cyd-SYNTH-VIBEWARE/compare/e04ed20b12d5de9c3701ae0d2b4f11584a04d685...bc18aba95ad218b0f29620df7a2ecfd08c504b04) contains no changes under the three A-family instrument directories or their author workflows. Nevertheless, all three author pipelines and the added stress suites were freshly rerun at bc18aba9. Target memory figures and native assertion counts match the first recovery checkpoint.

| Instrument | Core blob | Renaissance test blob |
|---|---|---|
| PHASESPACE | `2a55bc4f7df4e4c8d9b2c371a47194104303c424` | `12e8eb0868f11ee92a342359b0bbef808e4c07b8` |
| CHRONOGRID | `0bef02f8b96f268c19067bc3f21f0b78eca5a766` | `c0df26d2c846a0731118e0047b6fb779949770b1` |
| XENOBIO | `7f156aa6864d13088bf31b09698b11de2ea285d4` | `8d6cb487faced8c5a5302207cf2271c6f3c2d567` |

PHASESPACE author workflow [46545958339](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958339), CHRONOGRID [46545958215](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958215) and XENOBIO [46545958229](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958229) each concluded success, attempt 1. The corrected shared [Renaissance stress run 46545958259](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958259) concluded **success**, with all eight instrument matrix jobs passing. This A-lane record directly inspected the three A-family stress logs; other lanes retain responsibility for their detailed findings. The earlier e04ed20b stress run 46544781822 failed because of a MORPHOGEN CLI invocation error; that adverse historical result is preserved and is not relabeled.

## Native algorithm and sanitizer results

| Instrument | Fresh added suite, GCC and Clang ASan/UBSan | Other native evidence |
|---|---|---|
| PHASESPACE | **1,404,031 checks** in each media-producing build; 1,382,190 changed PCM samples in the comparison; Engine **3,660 host bytes** | Linux and Windows CTest **3/3**: new suite 1,404,024 checks without file writes, legacy replay 1,303,219, desktop queue/panic regression. Legacy media replay 1,303,267 checks. |
| CHRONOGRID | **241,215 checks** in each media-producing build; 212,262 of 230,400 comparison PCM samples changed; Engine **184**, Control **92**, Surface **108**, Exchange **44 host bytes** | Linux and Windows CTest **3/3**: new suite 241,212 checks without file writes, legacy replay 2,891,672, desktop queue/panic/transport regression. Legacy media replay 2,891,693 checks. |
| XENOBIO | **36,456,302 checks** in each build; **72,000 ecological ticks** across the added stress cases; Engine **1,256**, Runtime **5,248 host bytes** | Linux and Windows CTest **3/3**. Existing six-scene replay, exact block partition PCM, lease, held-drag panic and 12,000 direct ecology ticks. Runtime: **576,000 exact PCM**, **100,000 FIFO events**, **100,000 publications**; concurrent read counts vary legitimately. |

New-suite source-relevant logs: [PHASESPACE job 142296612600](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958259/job/142296612600), [CHRONOGRID job 142296612744](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958259/job/142296612744), [XENOBIO job 142296612575](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958259/job/142296612575).

The shared stress workflow uses optimized GCC, strict warnings, `-ffp-contract=off`, and a separate Clang AddressSanitizer/UndefinedBehaviorSanitizer build with `-fno-sanitize-recover=all`, `ASAN_OPTIONS=halt_on_error=1` and `UBSAN_OPTIONS=halt_on_error=1`. Its successful directory comparison establishes byte equality between GCC and Clang generated files for PHASESPACE and CHRONOGRID. XENOBIO's added test emits no media; its older six-scene replay supplies media through the author workflow.

Existing PHASESPACE and CHRONOGRID replay/desktop tests also passed GCC ASan/UBSan in their author workflows: [PHASESPACE 142296611013](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958339/job/142296611013) and [CHRONOGRID 142296610347](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958215/job/142296610347). XENOBIO's Linux job ran Clang ASan/UBSan replay and runtime tests: [142296611766](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958229/job/142296611766).

Linux author builds report GNU C++ **15.2.0**. Windows author builds report MSVC **19.52.37029.0**. Toolchain versions for the separate Ubuntu 24.04 stress builds are retained in their artifact TOOLCHAIN.txt; they must not be substituted with the earlier local GCC 14.2/Clang 19 versions.

New-suite artifact records:

- [PHASESPACE 15438249141](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958259/artifacts/15438249141): seven generated WAV/PPM files plus logs/source/toolchain receipts.
- [CHRONOGRID 15437743796](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958259/artifacts/15437743796): paired time-field/neutral WAVs, one field PPM, logs/source/toolchain receipts.
- [XENOBIO 15438449056](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958259/artifacts/15438449056): numerical ecology logs/source/toolchain receipts.

The claim that twelve legacy CHRONOGRID WAVs remained byte-identical against #40 belongs to the earlier local comparison, not a fresh cross-commit check in these hosted jobs. The current legacy replay and frozen PHASESPACE sample hashes pass freshly.

## ESP32 compile/link and static resource reports

These are actual PlatformIO compiler/linker reports, not target execution or heap/stack measurements.

| Instrument / environment | Flash bytes | Static RAM bytes | Target job | Map-only artifact |
|---|---:|---:|---|---|
| PHASESPACE / cyd-phasespace | **379,213 / 3,145,728** (12.1%) | **27,632 / 327,680** (8.4%) | [142296611307](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958339/job/142296611307) | [15438408905](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958339/artifacts/15438408905) |
| CHRONOGRID / cyd-chronogrid | **374,829 / 3,145,728** (11.9%) | **25,440 / 327,680** (7.8%) | [142296610767](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958215/job/142296610767) | [15438034032](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958215/artifacts/15438034032) |
| XENOBIO / cyd-xenobio | **376,613 / 3,145,728** (12.0%) | **33,608 / 327,680** (10.3%) | [142296610500](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958229/job/142296610500) | [15439246214](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958229/artifacts/15439246214) |

Common build identity: PlatformIO **6.1.18**, espressif32 **6.10.0**, board `esp32dev`, Arduino framework package **3.20017.241212+sha.dcc1105b**, Xtensa toolchain **8.4.0+2021r2-patch5**, LovyanGFX **1.2.32**, XPT2046 v1.4 resolved to `d57f64c8b5f2bc5b8d10d121550806eeff7b06d9`, `huge_app.csv`. PHASESPACE explicitly disables floating-point contraction.

The inspected A-family adapters include an I2S/internal-DAC path and start muted; their audio task is created only after the explicit serial arming gate. They are distinct from the new foundry instruments' digital-only hash adapters. Compilation establishes neither DAC channel behavior nor acoustic output.

All three adapters request a **6,144-byte audio-task stack**. This is a configured allocation request; actual consumption and high-water marks remain unknown. Static RAM excludes later runtime allocations such as task stacks and DMA. The target rendering buffers comprise two 320-pixel rows (**1,280 bytes**) for PHASESPACE/CHRONOGRID and a 320-pixel row plus four-row transfer strip (**3,200 bytes**) for XENOBIO. No full target framebuffer or PSRAM is required by these adapters.

Target artifacts deliberately contain map/toolchain/source/checksum evidence, not installable firmware. The XENOBIO target job also compiles and executes the native target-input gate model; that is modeled input behavior.

## Windows packages and packaging scope

| Instrument | Windows artifact | Artifact archive bytes | GitHub artifact SHA-256 |
|---|---|---:|---|
| PHASESPACE | [15438078908 — phasespace-windows](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958339/artifacts/15438078908) | 2,221,454 | `edc319d71937c839798df6c98c335a5db579b6090e46bc8e165d52aa0b9fb520` |
| CHRONOGRID | [15439336192 — chronogrid-windows](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958215/artifacts/15439336192) | 2,881,048 | `47f0c600ba4f72033cc13f3f9d3ce212752586ed05ab00f4bda3a5dc940cede9` |
| XENOBIO | [15438702430 — xenobio-windows-author](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958229/artifacts/15438702430) | 2,391,938 | `ac6c244440d9caaa42a3ebfc9add8e5ce036f5d98108712bca67fa82a0f9f5cb` |

These digests identify the outer GitHub Actions artifact archives. Each package also carries its own ZIP hash and payload manifest. As observed in the artifact API, all are unexpired with expiry **2027-03-01T00:31:49Z**; artifact retention is not permanent archival.

Source-relevant Windows logs: [PHASESPACE 142296611301](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958339/job/142296611301), [CHRONOGRID 142296610795](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958215/job/142296610795), [XENOBIO 142296610845](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46545958229/job/142296610845).

PHASESPACE and CHRONOGRID verify seven exact native source identities, extract their packages, rerun all three regressions, rebuild from extracted source, rerun CTest, regenerate media, and invoke both extracted and rebuilt GDI smoke modes with exit-code checks. Payload gates report **38** and **36** covered files respectively. XENOBIO verifies **ten** exact extracted native source identities and **39** covered payload files, reruns the extracted core/runtime/renaissance binaries, compares **15** regenerated media files, and invokes extracted GDI smoke. Its workflow does **not** rebuild the extracted source; do not attribute the other two instruments' rebuild gate to it.

The package gate's four positive and twelve negative fixtures passed. PE import gates reject accidental external MSVC C++ runtime dependencies. The automated GDI smoke modes are graphical/core tests; they do not establish audible device playback, interactive human usability, or physical CYD behavior.

## First gestures and later owner assessment

These are proposed assessment interactions after the separate hardware/deployment gates are satisfied. No flashing is authorized by this record.

| Instrument | First gesture | Explore | Stress | Judge later |
|---|---|---|---|---|
| PHASESPACE — phase-memory basins | Press M, drag into the field's top 32 pixels and release; four bars identify the new topology. Sweep from upper to lower field. | Hold the Flux patch near attraction then repulsion; toggle M's alternate potential; capture an R gesture crossing the center, reverse it and change playback speed; compare scale and continuous pitch. | Fast reversed captured gesture, then M/Q changes and panic. | Expressive contrast, oscillator-trail legibility, gesture reliability, harshness, continuity and recovery. |
| CHRONOGRID — painted time | Start transport; drag from a lane's lower-right subdivision number into its upper cells to paint fast cyan timing. | Paint a slow magenta basin in a tone lane; catch a drum lane up with a fast channel; combine follow/oppose rules; sweep through the middle to erase the field without resetting fractional phase. | Dense alternating fast/slow cells, change subdivision while playing, then panic. | Audible clock relationships, visible playhead causality, lane-drag reliability, continuity, cadence and recovery. |
| XENOBIO — trophic memory | Select BAL and FEED, then draw a fertile corridor. | Feed a corner and release to expose memory; ATTRACT brings species together; DISTURB makes a nutrient/fertility scar; after extinction, FEED seeds a cultivator without wiping the field. | Sweep ATTRACT across DENSE, switch to DISTURB, then panic. | Ecological/audio causality, species and field readability, responsiveness, noise, panic and scene recovery. |

## Remaining gates and interpretation

- All three remain **Draft/HOLD**. The automatic author jobs and this separately inspected evidence support cloud-qualified candidate status, not independent repository acceptance or physical acceptance.
- Actual touch calibration, panel appearance/tearing/cadence, GPIO26 and I2S/DAC behavior, sound quality/noise, device cancellation latency, runtime heap/stack and deadline margins, thermal stability and long physical operation remain **NOT RUN**.
- XENOBIO's ecology update still executes synchronously every 1,200 generated audio samples; the bound on work is not a measured worst-case target deadline. PHASESPACE's fourth topology adds bounded table interpolation and smoothing. CHRONOGRID adds bounded per-lane timing-field lookup. Target cost must be measured on the actual device.
- Board identity and target dependency/redistribution rights HOLDs recorded by the donor adapters remain open. No installable target artifact, flash, mainline merge or hardware claim is supplied here.
- The target/source/Windows evidence applies to this exact checkout. A later cumulative head needs its own relevant checks, or a documented exact blob comparison for unchanged instrument sources. Do not infer a whole-portfolio pass from these three successful lanes.
