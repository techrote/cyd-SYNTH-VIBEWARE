# A-lane final cloud receipt at 8910642f and SPECTRAL MOUTH review

Draft/HOLD. Recorded 2026-12-01. This supplement closes the XENOBIO extracted-source rebuild gate and the nine-profile compile batch using inspected hosted logs, then records lane A's independent review of the final speech DC correction.

## Source identities and scope

Final code head: [8910642fbe42907469be32d302ebf8e15844fee2](https://github.com/techrote/cyd-SYNTH-VIBEWARE/commit/8910642fbe42907469be32d302ebf8e15844fee2), tree `e585e42c71091b0d62353d510df1f5322d8ffac5`.

The completed hosted jobs documented below executed **8910642fbe42907469be32d302ebf8e15844fee2**. Their logs explicitly identify that checkout; the batch also records tree `e585e42c71091b0d62353d510df1f5322d8ffac5`.

The [e67d2178-to-8910642f comparison](https://github.com/techrote/cyd-SYNTH-VIBEWARE/compare/e67d2178d50d517ed583ecdc41892368c2a97952...8910642fbe42907469be32d302ebf8e15844fee2) changes SPECTRAL MOUTH core/README, its regression and two speech checkout workflows. It changes **no PHASESPACE, CHRONOGRID, XENOBIO or nine-profile batch input**. Both checkpoints passed the nine-profile batch, and the final-head jobs below were freshly rerun. These receipts therefore establish final-head execution as well as source continuity.

Detailed A-family algorithm counts, flash/static RAM, Windows package identities and owner gestures for the earlier bc18aba9 checkpoint are preserved in Markdown blob `4e01e7b500038c1d3316b6121e46caf8056db33a`. The new XENOBIO gate supersedes that record's open extracted-source rebuild item.

## XENOBIO extracted-source rebuild: closed

[XENOBIO workflow 46548676845](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676845) completed successfully at 8910642f. Lane A inspected its [Windows log, job 142306035239](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676845/job/142306035239), Linux log 142306035325 and target log 142306035151.

The workflow-only addition is blob `83f5b3e85344db39721e3fb3e20cefe428eda01e`, first staged in detached commit `dbac2d90f731571d67b2d07b87ae0091e86eae7f`. Its 24 added lines preserve the existing raw-source hashes, manifest and PE-import checks.

Observed Windows gates:

- Ten exact extracted native source identities and 39 manifest-covered payload files.
- Shipped executable replay/runtime/renaissance regressions and graphical smoke.
- Fresh configuration and build of all native CMake targets from `extracted Xeno/source` into the spaced path `rebuilt Xeno`.
- Rebuilt CTest **3/3 PASS**, including **36,456,302** ecological assertions, **576,000** exact PCM samples, **100,000** FIFO events and **100,000** snapshot publications. Concurrent reader counts are intentionally scheduling-dependent.
- Rebuilt graphical smoke and regeneration of all **15 WAV/PPM files**, with exact filename and SHA-256 agreement against the extracted package.

The log records the final combined gate success at **2026-12-01T00:57:14Z**. This closes a concrete source-reproducibility gap; the smoke mode does not open an audio endpoint.

| Receipt | Identity |
|---|---|
| Windows package | [Artifact 15439892921](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676845/artifacts/15439892921), `xenobio-windows-author`, **2,391,915 bytes** |
| Outer artifact SHA-256 | `e967546a6877e33e7eb1fc47a32f4ea85f2102863078caaa958f0423ba4bd547` |
| Target map evidence | [Artifact 15439818159](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676845/artifacts/15439818159), no installable image |
| Target linker report | **376,613 / 3,145,728 flash bytes**, **33,608 / 327,680 static RAM bytes** |
| Artifact expiry observed | **2027-03-01T00:51:51Z** |

The target size is a compiler/linker result. Actual heap, stack high-water marks, deadlines and physical playback remain unknown.

## Nine standalone profiles: compile/link complete

[Batch workflow 46548676658](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676658), [job 142306033899](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676658/job/142306033899), attempt 1, completed **success** at **2026-12-01T01:05:32Z**.

The inspected log shows **11/11 host-contract tests**, exact commit/tree validation, and nine separate compile/link PASS records:

| Profile | Instrument |
|---|---|
| `cyd-phasespace` | PHASESPACE |
| `cyd-chronogrid` | CHRONOGRID |
| `cyd-xenobio` | XENOBIO |
| `cyd-port-xeno` | Xenoresonator |
| `cyd-port-chrono` | Chronomorph |
| `cyd-port-ecophon` | Ecophon |
| `cyd-port-ecophon-timer` | Ecophon timer variant |
| `cyd-phosphor-frontpanel` | PHOSPHOR digital-only frontpanel |
| `cyd-grimoire-frontpanel` | Grimoire digital-only frontpanel |

The batch compiles standalone profiles from one source archive. Ecophon contributes two profiles, so these nine builds represent eight instrument families. MEMBRANE, HYBRID, MORPHOGEN, GLYPH and the speech profiles have separate coverage outside this batch.

Each profile uses an isolated PlatformIO directory. The successful job requires the map file and per-profile checksum manifest, then verifies the batch-wide manifest and completion marker. The artifact contains build/package logs, map files, source identities, usage/ELF-hash receipts and checksums. It contains no installable firmware.

[Artifact **15439969234**](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676658/artifacts/15439969234): `integration-nine-profile-board-evidence-no-firmware`, **5,654,029 bytes**, outer SHA-256 `240a238dcac8984ee68778a17ebfd9b682753ed0c90b57fa6344ec250741375d`. Observed expiry **2027-03-01T00:51:51Z**. Individual target usage values are retained in the receipts; this supplement does not invent runtime measurements from them.

## Fresh A-family stress at the final head

Lane A inspected the source-relevant logs in [Renaissance stress run 46548676609](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676609). Each of the following passed in optimized GCC and independently in Clang ASan/UBSan with strict warnings, noncontracted floating point and fail-fast sanitizer settings:

| Instrument | Checks in each build | Inspected job |
|---|---:|---|
| PHASESPACE | **1,404,031** | [142306035296](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676609/job/142306035296) |
| CHRONOGRID | **241,215** | [142306035346](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676609/job/142306035346) |
| XENOBIO | **36,456,302** | [142306035410](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676609/job/142306035410) |

Host sizes remain PHASESPACE Engine 3,660 bytes; CHRONOGRID Engine/Control/Surface/Exchange 184/92/108/44 bytes; XENOBIO Engine/Runtime 1,256/5,248 bytes. PHASESPACE/CHRONOGRID generated-file comparisons passed across the two compilers. XENOBIO's added suite covers 72,000 ecological ticks and emits numerical evidence; its separate replay supplies audiovisual files.

## Independent SPECTRAL MOUTH DC source review

Reviewed published final core blob `f36c3f774728c97e238068f510c8c9b307adba0f` and regression blob `91bb026c2a9b50ed4c9638b36fb5de6bec1b4ab4` at 8910642f. The published diff matches the narrow local source inspected before the executor became unavailable again.

The existing high-pass precedes an asymmetric waveform limiter. The change estimates and subtracts the mean **after** that limiter. For finite limited samples and a mean estimate within +/-12,000, the update is convex:

`newMean = oldMean + 0.005 * (limited - oldMean)`.

The estimate remains bounded. After updating, the maximum real-arithmetic subtraction magnitude is `0.995 * 24,000`; half gain therefore bounds the pre-clamp result to **11,940 counts**. This leaves margin below the final +/-12,000 clamp, avoiding another ordinary clipping stage that could recreate the same DC problem. Floating-point roundoff does not consume the 60-count margin in the bounded arithmetic considered here.

The state advances once per generated sample, preserving the existing caller-partition contract. `reset_voice()` clears the added four-byte state on panic, start and completion. Pause preserves it alongside the rest of the voice, so deterministic resume semantics remain intact. No allocation, queue or cross-thread ownership change is introduced.

This deliberately applies half gain and approximately a 19 Hz post-limiter high-pass at 24 kHz. Near-zero means are measured score/window witnesses, not a guarantee for every short gesture interval. Acoustic impact still requires later audition.

The regression warms the actual looping score for 24,000 samples, measures 96,000 samples, checks mean/activity/headroom and panic reset, and checks finite bounded estimator state during parameter stress. Existing split-buffer, live-edit, replay, pause/resume and held-panic cases remain. Lane A found **no blocking source defect**.

Lane A also inspected the completed final-head [speech stress log 142306035309](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46548676609/job/142306035309). GCC and Clang ASan/UBSan each report **3,096,041 checks**, post-limiter mean **-0.230417 PCM counts**, peak **8,254**, and RMS **2,234.533569** for the stated actual-core looping fixture. Both report host Spectral/Panel sizes **3,248/5,532 bytes**. Root retains the separate negative-control evidence. This is independent source and hosted-log review; it is not physical audio evidence.

## Disposition

Cloud code/build/package gates described here are closed for their stated source identities. All hardware, touch, LCD, DAC/I2S, audio quality, latency, RF, thermal and long physical stability observations remain **NOT RUN**. Donor histories and predecessor candidates remain preserved. No flashing, mainline merge, installable target artifact or physical acceptance follows from this record.
