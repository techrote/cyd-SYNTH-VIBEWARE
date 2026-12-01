# Instrument Renaissance — audition and qualification guide

**Draft/HOLD · classic ESP32-2432S028R · cloud-only engineering · 1 December 2026**

The successor advances six existing instruments and adds two substantial instruments: MORPHOGEN and GLYPH. With the preserved cumulative and speech donors, this branch contains sixteen instrument identities. They remain separate applications and target profiles. There is no combined sixteen-engine binary, new plugin system, physical acceptance, automatic merge or flashing.

The implementation freeze is commit **8910642fbe42907469be32d302ebf8e15844fee2**. Later handoff-only commits preserve its instrument and workflow blobs. The deliverable is [Draft PR #41](https://github.com/techrote/cyd-SYNTH-VIBEWARE/pull/41), branch `renaissance/instrument-renaissance-001`, based on the ten-instrument MEMBRANE candidate #40. The PR binds cloud checks and evaluator packages to exact commits. This guide describes the implementation and the later physical assessment.

## Portfolio decisions

**PROMOTE** means retain the advancement in this separate successor for owner audition. It does not mean mainline or hardware acceptance. **CANDIDATE** identifies the two new instruments, whose target scheduling and performance character need further assessment. **LAB** identifies exploratory regimes within working instruments.

| Instrument | Decision | Substantive change |
|---|---|---|
| PHASESPACE | PROMOTE | Signed phase-memory basin, attraction/repulsion and optional second phase well. |
| CHRONOGRID | PROMOTE | Painted local time changes actual clocks without restarting fractional phase. |
| XENOBIO | PROMOTE | Grazers, hunters and cultivators interact through predation, symbiosis, soil and scent. |
| PHOSPHOR | PROMOTE; two LAB regimes | Painted optical boundaries and delayed field state alter image and synthesis features. |
| MEMBRANE | PROMOTE | Anisotropic stretch and three spatial damping pins prepare the sixteen-mode surface. |
| SPECTRAL MOUTH | PROMOTE | Fixed sample-clock updates, spectral glides and partition-independent gesture replay. |
| MORPHOGEN | CANDIDATE; Metabolism LAB | A chemical sheet drives four movable gradient/front/turnover pickups. |
| GLYPH | CANDIDATE; Palimpsest LAB | Drawn geometry becomes a score traversed by four sound-generating cursors. |

The aggressive XENOBIO predator trial was **REJECTED** after scripted dense scenes lost all grazers. The retained model uses hunger-gated bites, longer hunter steps and different metabolism; selected balanced scenarios retain all three roles. These witnesses do not guarantee permanent coexistence. No extra instrument was added merely to increase the count.

## Start on desktop

Use the exact-head Windows packages linked from the PR/Actions receipts. Extract the entire archive, including DLLs and notices. Run one instrument at a time. Normal launches use the production native audio adapter; smoke modes can use dummy audio or a no-device path and are not listening tests.

MORPHOGEN and GLYPH use the same core in SDL and the digital target. Mouse contact simulates one physical contact. **Q exits; Esc panics.** Top numbered regions select six deterministic scenes; bottom regions select tools and PANIC. Panic requires release before a new gesture can play. Confirmed ordinary release deliberately leaves their autonomous systems sounding.

```sh
cmake -S instruments/morphogen -B build/morphogen
cmake --build build/morphogen --parallel 2
ctest --test-dir build/morphogen --output-on-failure
cmake -S instruments/glyph -B build/glyph
cmake --build build/glyph --parallel 2
ctest --test-dir build/glyph --output-on-failure
```

Install SDL2 development files for interactive builds. For replay-only builds add `-DMORPHOGEN_DESKTOP=OFF` or `-DGLYPH_DESKTOP=OFF`. Their replay executables accept `--media DIRECTORY` and generate six WAV/PPM pairs. The [speech build instructions](../instruments/tts-collection/README.md) retain the pinned P26 checkout requirement.


### Downloadable Windows candidates

These archives were built from implementation freeze 8910642f. They contain the relevant executables, source/media/notice receipts required by their existing packaging contracts, and checksums. Extract the whole archive. GitHub artifact retention is finite; [ARTIFACTS-8910642f.json](../evidence/instrument-renaissance-001/ARTIFACTS-8910642f.json) records outer digests, sizes and expiry dates.

| Candidate | Exact-code Windows artifact |
|---|---|
| PHASESPACE | [phasespace-windows](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676697/artifacts/15440476249) |
| CHRONOGRID | [chronogrid-windows](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676634/artifacts/15441180419) |
| XENOBIO | [xenobio-windows-author](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676845/artifacts/15439892921) |
| MEMBRANE | [membrane-windows-owner-candidate](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676626/artifacts/15441240127) |
| PHOSPHOR | [phosphor-windows-owner-candidate](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676598/artifacts/15440960576) |
| MORPHOGEN | [morphogen-windows-owner-candidate](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676632/artifacts/15440336609) |
| GLYPH | [glyph-windows-owner-candidate](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676632/artifacts/15440137233) |
| VOCALIS / PHONOGRID / XENOLALIA / SPECTRAL MOUTH | [four-instrument speech collection](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676629/artifacts/15440411498) |

These are native audition candidates, not installable CYD firmware. Preserved PORT/HYBRID packages retain their original donor identities.

## Gestures worth auditioning

### PHASESPACE — phase-memory basins

**First gesture:** press M, drag into the top 32 pixels of the field and release. Four bars identify the new topology. Sweep vertically through attraction, weak coupling and repulsion while horizontal position controls pitch.

**Explore:** hold Flux near the upper/lower edges; tap M to add the second phase well; capture an R gesture crossing the middle and reverse it; compare scale and continuous pitch with Q. Actual oscillator geometry forms the trails. This is bounded delayed coupling, not a claim of mathematical chaos.

**Stress:** reverse a fast captured gesture, switch M/Q and panic. **Judge later:** expressive contrast, phase-trail readability, touch reliability, acoustic harshness, continuity and recovery. [Detailed controls](../instruments/phasespace/RENAISSANCE.md).

### CHRONOGRID — painted time

**First gesture:** start transport. Drag from a lane's lower-right subdivision number into its upper cells to paint a cyan fast channel. Paint the lower part for magenta slow time; sweep through the middle to erase.

**Explore:** slow a tone lane while drums remain neutral; accelerate a kick channel to catch another clock; combine the field with follow/oppose rules; erase beneath a moving playhead without resetting phase. A tap on the subdivision number still changes it. A drag edits time. The white fractional marker comes from the actual clock.

**Stress:** alternate dense fast/slow cells, change subdivision during playback and panic. **Judge later:** audible clock relationships, playhead causality, lane-drag reliability and continuity. [Detailed controls](../instruments/chronogrid/RENAISSANCE.md).

### XENOBIO — trophic memory

**First gesture:** choose BAL and FEED, then draw a fertile corridor. Orange round grazers eat plants; cyan diamond hunters pursue grazers; magenta cultivators replenish fertility and share energy.

**Explore:** feed a corner and release to expose memory; ATTRACT brings roles together; DISTURB leaves a nutrient/fertility scar; after extinction, FEED seeds a cultivator without clearing the field. Sound follows actual grazing, hunting, sharing, birth and death events; species and energy affect voices.

**Stress:** sweep ATTRACT across DENSE, change to DISTURB and panic. **Judge later:** ecological/audio causality, role and field readability, responsiveness, noise and scene recovery. [Ecology and rejected trial](../instruments/xenobio/RENAISSANCE.md).

### MEMBRANE — prepared matter

**First gesture:** strike near the centre. Start a new contact inside the leftmost 12-pixel cyan grip and drag inward to stretch; release preserves preparation.

**Explore:** vary vertical tension and horizontal anisotropy, then strike again; start at the rightmost amber grip and drag a damping pin onto the surface; place up to three pins at different modal positions; switch to RUB and move across a pin. A fourth pin replaces the oldest. A new material clears preparation; panic retains it while silencing the surface. The model is an expressive sixteen-mode approximation, not a finite-element prediction.

**Stress:** alternate extreme stretches and overwrite pins while striking, then panic. **Judge later:** timbral change, useful damping placement, edge-grip reliability, continuity, image coherence and glitches. [Prepared-surface controls](../instruments/membrane/README.md#renaissance-prepared-surface).

### PHOSPHOR — optical cavities

**First gesture:** select a top scene and paint a bright arc. Start a new contact in the leftmost 12 pixels, then draw inward to form a chamber.

**Explore:** excite the chamber interior; start at the rightmost edge to erase an opening; freeze and inspect the actual field; compare positive echoes with Glacial/Verdure negative-echo cavity modes. The latter are LAB regimes with bounded optical instability. Clear removes field and geometry; panic retains the optical scene and mutes synthesis. Empty geometry alone produces no sound.

**Stress:** paint and erase dense boundaries while changing scenes, then drag into PANIC. **Judge later:** whether geometry changes sound usefully, edge-gesture practicality, temporal coherence, cadence and continuity. [Cavity controls](../instruments/phosphor/README.md#renaissance-painted-optical-cavities).

### SPECTRAL MOUTH — continuous articulation

**First gesture:** launch SPECTRAL MOUTH, start playback, select F1/F2/F3 and drag a trajectory through the spectral field.

**Explore:** compare a moving formant with the smoothed sounding markers; record edits and replay them; alter pitch, voicing and cell duration during playback; use UNDO and switch between phonetic and free spectral scenes. Coefficients update on a fixed 32-sample clock. Capture/replay uses 128-sample gesture quanta; it is not sample-exact sub-quantum capture.

**Stress:** shorten the current cell while editing a band, then drag the held contact into the top-right PANIC region. Release before restarting. The same held-drag panic repair covers XENOLALIA. **Judge later:** articulation continuity, phrase/edit coherence, control reachability, unwanted clicks/noise and recovery. [Speech collection controls](../instruments/tts-collection/README.md).

### MORPHOGEN — chemical fronts

**First gesture:** tap to seed and start, then draw a trail. The 40×25 reaction/diffusion sheet keeps evolving after release.

**Explore:** seed a ring; choose INHIBIT and cut through it; choose PROBES and move the white pickup onto a front; compare a quiet area with a changing boundary. A new probe gesture cycles the selected pickup. Gradients bend frequency, boundary strength chooses harmonic relationships, and front turnover excites amplitude. This goes beyond assigning notes to bright pixels.

The six regimes are Coral, Mitosis, Labyrinth, Frontier, Islands and **Metabolism (LAB)**. Metabolism adds bounded population/resource feedback and periodic regime change. These are computational regimes, not acoustic quality claims.

**Stress:** hold SEED while circling the field, relocate pickups, switch scenes and panic. **Judge later:** front-to-sound causality, probe readability, autonomous behaviour, release semantics and glitches. [Implementation and bounds](../instruments/morphogen/README.md).

### GLYPH — executable geometry

**First gesture:** draw a curve and release. A tap creates a small closed cell. Open strokes bounce; closed strokes circulate.

**Explore:** contrast a loop with an open zigzag; WARP a vertex while its cursor passes; put paths across each other and watch encounter rings; ERASE a path and hear its voice converge to silence. Height sets pitch regions, corners excite and colour voices, and cursor proximity creates shared pulses. New drawings replace four lanes cyclically. Long drawings compact deterministically within 64 points per lane.

Scenes are Orbits, Crossing, Braids, Sigils, Rain and **Palimpsest (LAB)**. Palimpsest rewrites one bounded vertex per lane every two seconds; sound changes through the altered geometry. The final row-span renderer keeps shallow paths continuous without a target framebuffer. An independent line-walk regression fails against the earlier renderer and passes against the repair; all six WAVs remain byte-identical.

**Stress:** make a long dense scribble, warp continuously and drag into PANIC. **Judge later:** shape readability, timing/pitch continuity, useful encounters, touch accuracy and recovery. [Implementation and controls](../instruments/glyph/README.md).

The SPECTRAL PCM audit also found limiter-induced DC after the original high-pass. A bounded post-limiter mean estimator now removes that offset; explicit half gain reserves the subtraction excursion. This intentionally lowers output level. The free-spectrum example changed from -455.426 to 0.400 mean PCM counts. These are score/window witnesses, not a guarantee for every short gesture.

## Actual-core visual specimens

The following sheet contains unscaled 320×240 frames produced by the actual replay cores. Labels are outside each frame. It is not a UI mockup, a photograph or a prediction of LCD appearance. [Selected frame/WAV identities](../evidence/instrument-renaissance-001/media-selection.json) and [digital PCM statistics](../evidence/instrument-renaissance-001/pcm-statistics.csv) make the specimens traceable.

![Eight actual-core replay frames](../evidence/instrument-renaissance-001/portfolio.png)

## Bounded implementation and target evidence

The baseline assumes no PSRAM. Map RAM is linked static storage, not total live memory. It excludes later task stacks, DMA and other heap allocations. Host sizeof values are structure receipts, not measured device heap or stack use.

| Instrument | Core/state bound | Scheduling and causality |
|---|---|---|
| PHASESPACE | Engine 3,660 host bytes, including 8 new bytes | Bounded extra table interpolation only in the fourth topology; actual oscillator geometry supplies the display. |
| CHRONOGRID | Engine 184, Control 92, Surface 108, Exchange 44 host bytes | Four 32-bit words encode 64 time cells; bounded per-track lookup. |
| XENOBIO | Engine 1,256, Runtime 5,248 host bytes; eight voices | Two new 160-byte fields; at most four sound events per 20 Hz ecological tick. |
| MEMBRANE | Engine 648, Panel 1,112, Board 1,808 host bytes; sixteen modes | Three pins, fixed pole interpolation over 256 samples, no per-sample coefficient trigonometry. |
| PHOSPHOR | Engine 12,632 host bytes; four voices | 500-byte boundary mask and 4,000-byte echo plane; field/features stay outside the audio owner. |
| SPECTRAL MOUTH | Spectral 3,248, shared Panel 5,532 host bytes | Three resonators, 32-sample coefficient quanta, 96 gesture events, four extra bytes for output DC state. |
| MORPHOGEN | Engine 8,156, Snapshot 2,048, Session 15,112 host bytes | 40×25 Q12 field, four probes/voices, one 40-cell row every 16 samples. |
| GLYPH | Engine 1,404, Snapshot 1,244, Session 5,948 host bytes | Four 64-point paths/voices, geometry every 96 samples, six encounters and bounded trails. |

The foundry adapters use a 64-event SPSC queue and three snapshot slots with exclusive atomic ownership. Rendering cannot hold an audio lock; a delayed display loses snapshots. Session panic is observed at callback boundaries, so a block already in progress may finish. Both profiles request a 6,144-byte PCM-task stack and use a 2,560-byte four-row transfer strip plus a 640-byte row buffer. These are configured allocations, not measured stack use.

MORPHOGEN's final row completes array swaps and feature reductions, creating a larger work burst than an ordinary row. XENOBIO's bounded ecology update still runs synchronously every 1,200 generated samples. Their worst-case target deadlines remain unmeasured. Linked image fit is not proof of real-time audio performance.

| Actual compile/link checkpoint | Static RAM bytes | Application flash bytes |
|---|---:|---:|
| PHASESPACE | 27,632 | 379,213 |
| CHRONOGRID | 25,440 | 374,829 |
| XENOBIO | 33,608 | 376,613 |
| MEMBRANE | 28,812 | 347,689 |
| PHOSPHOR | 54,432 | 360,533 |
| SPECTRAL MOUTH / XENOLALIA frontpanel | 35,228 | 378,745 |
| MORPHOGEN | 45,968 | 335,165 |
| GLYPH, repaired renderer | 35,192 | 337,321 |

These reports use 327,680-byte RAM and 3,145,728-byte application-flash limits. [A evidence](../evidence/instrument-renaissance-001/A-FINAL-CLOUD-SUPPLEMENT.md), [C evidence](../evidence/instrument-renaissance-001/C-QUALIFICATION-E67.md) and [B receipt](../evidence/instrument-renaissance-001/B-FOUNDRY.json) bind the figures to executed commits/jobs. The speech row is the final 8910642f compile/link report ([job 142306035431](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676929/job/142306035431)); it covers the shared two-instrument frontpanel. [The principal's qualification record](../evidence/instrument-renaissance-001/ROOT-QUALIFICATION.md) records final source and PCM evidence.

PHASESPACE/CHRONOGRID/XENOBIO retain serial-armed legacy I2S/internal-DAC adapters. MEMBRANE, PHOSPHOR, speech and the foundry profiles are digital engineering paths. In particular, **MORPHOGEN and GLYPH do not configure DAC, I2S, GPIO26 audio or an amplifier**: PCM feeds a diagnostic hash. Their target builds are platform-integration candidates, not sound-producing owner firmware.

## Qualification and useful negative controls

The native stress matrix builds the eight selected entries with optimized GCC and Clang ASan/UBSan, replays deterministic controls, and compares generated media where present. The new instruments each produce six WAV/PPM pairs and run 120 seconds of simulated malformed input, scene churn, panic/release and bounded-state stress. Session fixtures exercise queue overflow, stalled presentation and concurrent snapshot publication.

The tests establish more than successful compilation:

- PHASESPACE: 1,404,031 added checks with media; existing topology/patch PCM gates retained.
- CHRONOGRID: 241,215 added checks; clock-integral witness and preserved original twelve WAVs in the original local comparison.
- XENOBIO: 36,456,302 ecological checks and 72,000 added ticks; the extracted-source Windows rebuild now regenerates all 15 media files exactly.
- MEMBRANE: 1,728,000 exact partitioned PCM samples across twelve prepared scenes; all twelve original STRIKE/RUB signatures remain gates.
- PHOSPHOR: 864,000 exact reference/split PCM samples and 20,736,000 exact pixels, topology ablation and wall containment.
- SPECTRAL MOUTH: 3,096,041 added checks after the DC correction. Bypassing the final DC stage fails the actual looping-score mean test (-243.800 counts versus -0.230 with correction).
- GLYPH: the old renderer fails the independent centreline test; the repaired renderer passes horizontal/shallow/steep/reversed/degenerate lines and four-/seven-row partitions. Six WAVs remain byte-identical.

Windows delivery preserves source identities, checksums, dependency checks and regression witnesses. PHASESPACE, CHRONOGRID, XENOBIO, MEMBRANE, PHOSPHOR and the two foundry evaluators include clean extracted-source rebuild gates. Foundry original/extracted/rebuilt SDL smokes use the actual Windows video driver, renderer readback and callback PCM; dummy audio in a smoke is not evidence of listening. The speech collection retains separate native WinMM lifecycle/no-endpoint distinctions.

The existing nine-profile cumulative build compiles eight inherited families, including two Ecophon variants. MEMBRANE, two speech frontpanels and the two foundry targets have separate build coverage. These are separate profiles, not one combined firmware. Artifacts retain source/map/toolchain/media evidence; no installable target images are delivered.

The first reconstructed MORPHOGEN stress run failed because its command used a bare output-directory argument instead of --media DIRECTORY. That harness failure was preserved, corrected, and followed by successful fresh runs. Source recovered after an executor outage was freshly qualified; earlier local passes were never relabeled as exact identity of unverified recovered blobs. Local sanitizer runs disabled LeakSanitizer because of host restrictions; hosted sanitizer runs retain their own recorded settings.

## Preservation, provenance and remaining HOLDs

The mission used one principal and exactly three Pro subagent lanes. Existing-instrument, new-instrument and polish/review work remained separate; the principal owned integration. Each coherent code milestone was committed and pushed, including recovery after local executor failures.

Frozen accepted/main and cumulative references remain unchanged:

| Reference | Exact head |
|---|---|
| main | bf08fb5a38a7fa692026af3bfb08943fb72506ef |
| #17 | bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774 |
| #39 | 688975bed21fc2fbfca3663d9d48540d600f5aa4 |
| #40, successor base | b9f86bd0d0a1b456bffebd0afb88fb6a0f66da39 |
| #36, four-instrument speech donor | c13f7111d32b3800e5367405be2db31b92291a56 |
| PLATFORM P26 | 57859079fac8bf8253cca8aaff2a463f6578b2f5 |
| P27, inspected but not adopted | b56e6b320e34bfed6df4917c14b197fa6b8ba013 |

PORT cores and the optional HYBRID/VECTORFIELD tree were preserved. No S3/C3 node, radio, SD or auxiliary transport is required by either new instrument. No inter-instrument framework or new network was added.

CYD-VISI0NS was inspected read-only at 92201346f578607934c5347b536fc43f7e2f2728. Packed masks, immutable prepared state and explicit tile ownership informed the review. No VISI0NS code, assets, benchmark results or hard dependency were imported. [The C provenance report](../evidence/instrument-renaissance-001/C-INSTRUMENT-POLISH-001.md) records the source links.

Physical audio/speaker/DAC quality, GPIO26/I2S behavior, touch calibration/feel/latency, LCD quality/tearing/cadence, runtime heap/stack/deadlines, RF, thermal and long hardware stability are **NOT RUN**. Existing dependency/redistribution, board identity, PLATFORM isolation and physical acceptance HOLDs remain. Mainline merge and flashing require separate explicit owner authorization; neither happened here.

For later physical assessment, use each instrument's First gesture, Explore, Stress and Judge prompts above after the separate board/output gates are resolved. Desktop audition can assess the shared algorithms sooner, while preserving the distinction between generated media and the eventual physical instrument.
