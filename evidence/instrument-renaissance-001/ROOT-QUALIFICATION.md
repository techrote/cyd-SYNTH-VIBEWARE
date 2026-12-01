# Principal qualification record — INSTRUMENT-RENAISSANCE-001

**Draft/HOLD. Cloud execution only. No merge, release or flashing.**

## Exact implementation freeze

Code commit: [8910642fbe42907469be32d302ebf8e15844fee2](https://github.com/techrote/cyd-SYNTH-VIBEWARE/commit/8910642fbe42907469be32d302ebf8e15844fee2). Tree: e585e42c71091b0d62353d510df1f5322d8ffac5. The handoff commit adds only root documentation, catalogue and evidence. Instrument and workflow blobs remain those of this implementation freeze.

| Selected core | Git blob at the freeze |
|---|---|
| PHASESPACE | 2a55bc4f7df4e4c8d9b2c371a47194104303c424 |
| CHRONOGRID | 0bef02f8b96f268c19067bc3f21f0b78eca5a766 |
| XENOBIO | 7f156aa6864d13088bf31b09698b11de2ea285d4 |
| MEMBRANE | 7aadb807714888d83849efe09c2de209854f90e6 |
| PHOSPHOR | ea12d14a24e0ccc2f87aeca2e73d63b4c153747b |
| SPECTRAL MOUTH / XENOLALIA shared core | f36c3f774728c97e238068f510c8c9b307adba0f |
| MORPHOGEN | fe4894023d6065da02ca136945760746dfa1f038 |
| GLYPH | 8970f3bd294be6ebd74441008726ffb0f52a9fe5 |

The principal independently reread the live refs after implementation: accepted main bf08fb5a, #17 bf4a9dff, #39 688975be, #40 b9f86bd0, P26 57859079 and P27 b56e6b32 remain unchanged. The API comparison from #40 to the implementation freeze contains no changed path under cluster/ or instruments/fm1-ports/. The four-instrument speech donor is c13f7111; P27 was inspected and not adopted.

## Cloud checks and their scope

**All eleven workflows and all 36 jobs completed successfully at the implementation freeze.** [CI-8910642f.json](CI-8910642f.json) records every observed job and source head. The following completed workflow runs qualify the implementation freeze. The principal inspected current run/job metadata and the material source, regression and target-size log lines. Detailed lane reports retain the independently inspected lower-level evidence.

| Workflow | Completed run at 8910642f | Scope |
|---|---|---|
| PHASESPACE | [46548676697](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676697) | Native, Windows and ESP32 target |
| CHRONOGRID | [46548676634](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676634) | Native, Windows and ESP32 target |
| XENOBIO | [46548676845](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676845) | Native, Windows/extracted-source rebuild and ESP32 target |
| MEMBRANE | [46548676626](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676626) | Prepared/legacy native, Windows rebuild and target |
| PHOSPHOR | [46548676598](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676598) | Cavity/legacy native, Windows rebuild and target |
| Renaissance foundry | [46548676632](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676632) | Both new Windows packages and digital targets |
| Renaissance stress | [46548676609](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676609) | Eight entries, GCC and Clang ASan/UBSan; exact generated-media comparisons where emitted |
| TTS collection | [46548676629](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676629) | Nine CTest cases, four Windows apps, corpus/lifecycle and speech regression |
| Nine-profile cumulative batch | [46548676658](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676658) | Eleven host contracts and nine isolated classic-ESP32 builds |
| TTS first wave | [46548676610](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676610) | Existing first-wave native/Windows/frontpanel |
| TTS second wave | [46548676929](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676929) | Final speech core, Windows and exact-head digital frontpanel |

The final [nine-profile batch at 8910642f](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676658/job/142306033899) passed eleven host-contract tests and all nine compile/link profiles. The principal inspected all nine PASS records and the receipt-manifest completion log. [A's final supplement](A-FINAL-CLOUD-SUPPLEMENT.md) retains exact custody and the preceding e67 checkpoint. The final map-only [artifact 15439969234](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676658/artifacts/15439969234) has outer SHA-256 240a238dcac8984ee68778a17ebfd9b682753ed0c90b57fa6344ec250741375d. Metadata-only handoff checks are separate from this frozen implementation qualification.

Across the cumulative batch and separate MEMBRANE, speech and foundry builds there are fourteen distinct classic-ESP32 profiles. The batch has two Ecophon variants; two speech profiles each contain two instrument identities. The optional HYBRID tree was preserved, not newly RF-qualified. These are separate executables, not a combined sixteen-instrument firmware image.

A green hosted graphical smoke verifies its defined event, renderer and PCM checks. It does not prove listening, human touch usability, physical LCD quality or real audio-device deadlines. Native threaded stress plus ownership review is not a general proof that every possible race is absent. Local sanitizer runs disabled LeakSanitizer where the host prevented it; hosted runs retain their recorded settings.

## SPECTRAL MOUTH: a measured DSP correction

The principal found a genuine post-limiter DC problem during the waveform audit. The existing high-pass preceded a limiter; asymmetric clipping reintroduced a mean offset. The correction estimates the mean after limiting, subtracts it per sample, and applies explicit half gain. For bounded input, the convex estimator and gain leave headroom below the final guard. This preserves the existing clipped shape before DC removal, with an intentional output-level reduction and approximately 19 Hz post-limiter high-pass.

| Actual render | Mean PCM before | Mean PCM after | Peak before | Peak after |
|---|---:|---:|---:|---:|
| spectral-baseline.wav | -107.779980 | 0.085313 | 12,000 | 7,366 |
| spectral-painted.wav | -127.810068 | 0.074600 | 12,000 | 7,527 |
| spectral-free.wav | -455.426172 | 0.399902 | 12,000 | 8,276 |
| spectral-corpus.wav | -114.155323 | -0.437155 | 12,000 | 7,535 |

The free example previously had 7,552 of 102,400 samples at the internal +/-12,000 limit. The correction does not claim to remove the intentionally retained pre-correction clipping character. Mean values depend on the score and analysis window.

The new regression warms the actual looping core for 24,000 samples and measures 96,000 samples. Bypassing only the new DC/headroom stage produces mean -243.800177 and fails the regression; the correction produces mean -0.230417, peak 8,254 and RMS 2,234.533569. This is an adverse control of the real instrument, not a filter-only unit test.

The corrected suite passed **3,096,041 checks** locally under GCC 14.2 optimized and GCC ASan/UBSan, with local LeakSanitizer explicitly disabled. The [fresh hosted collection-native log](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676629/job/142306034444) independently shows the same numerical witness under Clang sanitizer execution and all nine collection tests passing. The [Windows collection job](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676629/job/142306034083) passed its nine tests and produced the four-app package.

[A's independent source review](A-FINAL-CLOUD-SUPPLEMENT.md) checks estimator bounds, sample ownership, panic/reset and pause semantics. The final [speech target job](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676929/job/142306035431) explicitly checks out 8910642f and reports **35,228 static RAM bytes / 378,745 flash bytes**. Earlier inherited TTS standalone workflows used a synthetic merge checkout; both now select the exact PR head while preserving the unchanged P26 pin.

## Generated media and visual review

The principal executed the selected cores and inspected eight actual 320×240 frames. [portfolio.png](portfolio.png) places those unscaled frames in a labelled sheet; labels are outside the instrument pixels. [media-selection.json](media-selection.json) binds each selected frame to its PPM and corresponding WAV SHA-256. The final DC correction leaves all eight PPM identities unchanged; the speech WAV identity was updated.

[pcm-statistics.csv](pcm-statistics.csv) records **47 generated mono PCM examples**: sample count/rate, peak, mean, RMS, full-scale count, maximum adjacent difference and SHA-256. The final audit found **zero signed-16-bit full-scale samples**, with maximum absolute value **20,898**. This does not mean every engine avoids its own lower internal limiter, nor establish analogue headroom or acoustic quality.

The visual review found and corrected GLYPH's shallow-line gaps. The final row-span renderer passes an independent centreline walk and strip/reversal guards. Both A and C reviewed the change; C independently compared six before/after WAVs and inspected the new frames. Audio stayed byte-identical. The old renderer fails the added continuity regression. This is a concrete visual improvement tied to actual score geometry.

The complete WAV/PPM cohorts are retained in exact-source Actions artifacts and are reproducible from the committed replay programs. Artifact retention is finite; source and committed evidence identities remain the durable reference. No synthetic or image-generated mockups are presented as instrument output.

## Evidence index and disposition

- [Audition guide](../../docs/INSTRUMENT-RENAISSANCE-001.md): portfolio decisions, every first gesture, exploration, stress and later physical judgment.
- [A detailed checkpoint](A-CLOUD-bc18aba9.md) and [A final supplement](A-FINAL-CLOUD-SUPPLEMENT.md): phase/time/ecology, Windows rebuild and cumulative target closure.
- [B final receipt](B-FOUNDRY.json): both new instruments, all source identities, final GCC/Clang/Windows/target artifacts and bounds.
- [C report](C-INSTRUMENT-POLISH-001.md) and [C final supplement](C-QUALIFICATION-E67.md): prepared matter, optical cavities, independent graphics/provenance and package review.
- [Draft PR #41](https://github.com/techrote/cyd-SYNTH-VIBEWARE/pull/41): latest head, downloadable owner packages and final hosted status.

Repeated executor loss did not strand implementation: coherent source was committed and pushed continuously. Recovered source was freshly built; old local passes were not substituted for exact-source qualification. The final visual/media records were recovered, regenerated where necessary and checked before publication.

The experimental successor retains six promoted advances, two new candidates and explicit LAB regimes. **All physical gates remain HOLD**: audio/speaker/DAC quality, real touch, LCD appearance/cadence/tearing, GPIO26/I2S timing, RF, runtime heap/stack/deadlines, thermal and physical stability are not established. No physical board was used, no firmware was flashed, no mainline merge or automatic release occurred.
