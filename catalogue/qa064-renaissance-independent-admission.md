# QA064 — Renaissance foundry Windows disposition and first changed-instrument native batch (2026-12-01)

Exact #41 implementation 8910642fbe42907469be32d302ebf8e15844fee2, tree e585e42c71091b0d62353d510df1f5322d8ffac5; handoff 8666e662ab52c7d0f01545c3ca2b9baaeab5e313. #17 bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774, #39 688975bed21fc2fbfca3663d9d48540d600f5aa4 and #40 b9f86bd0d0a1b456bffebd0afb88fb6a0f66da39 observed unchanged, all Draft/HOLD. No predecessor qualification reruns. This is scoped component evidence, not approval of #41 as a collection.

## Foundry — scoped native/Windows/package software ACCEPTED

Independent workflow [46631037037](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46631037037), QA source c050f67fcd3647076851d3dd0e8d19d03e8c3544. Both jobs completed SUCCESS; downloaded both output artifacts and both original author archives, verified outer SHA256 against Actions receipts, ZIP CRC, and all 24 rebuilt WAV/PPM files against author package bytes locally (12/12 each). Read actual job logs, source receipts and graphical/replay/session outputs, not just job conclusions. The failed initial path preflight 46630864304 remains negative QA harness evidence; no code rejection inferred.

| Instrument | Job | Evidence artifact | SHA256 |
|---|---:|---:|---|
| MORPHOGEN | 142585316430 | 15479593565 | 59ce80d6296bc7e35be1eef5a3c934f3133d83395d232db57cb75285b26bf3d4 |
| GLYPH | 142585316773 | 15477369438 | 97af707860ffbd17cbdbf1caf7b1cb8b0040d70d7f42511e48adb60a1053d254 |

Original input IDs 15440336609 / 15440137233; outer SHA256 e384536586a3c635fd10d97f4956fbbaf56557f318b9b91809af7e2723c89f32 / 44d079acf6db3eb94af05ff0e32b03f907e257dd245bf4a1d7779eec16e9487e. Source receipts pin inner SHA256 4a3a3e6688bacc0031d3e13a8e261cf308b7c10ab620463d5f51a222d9fc7dcc / b1a239a0666caf4910d4e43c20b5fba0ab335c778bf931b729d99a69f0f6555e. Independent hosted checks: 70/70 manifest payloads, 22/22 source blobs; original and separately rebuilt source in fresh spaced paths; MinGW GCC 16.2.0, cleaned PATH, Windows SDL renderer and dummy audio. Six scenes each, queue overflow, held-contact suppression, render starvation, snapshot exchange, malformed touch/lease and 120-second stress. All three replay executions per instrument have identical logged replay hashes and 12/12 media parity; 72 hosted comparisons total (three sets per instrument). Local downloaded parity separately 24/24, not additional runtime execution.

| Instrument | Executable | Frames | Callbacks | Nonzero PCM | Post-panic nonzero | Active hash | Quiet hash |
|---|---|---:|---:|---:|---:|---:|---:|
| MORPHOGEN | original | 61 | 217 | 11884 | 0 | 6491837816171871907 | 588832444249169679 |
| MORPHOGEN | rebuilt | 61 | 217 | 11756 | 0 | 4113126843452446123 | 16673821281378049391 |
| GLYPH | original | 59 | 205 | 11545 | 0 | 1125173622496428195 | 10153589410926710299 |
| GLYPH | rebuilt | 58 | 208 | 11672 | 0 | 2602828983671063187 | 15540422596097256379 |

Graphical smoke hashes are expected to vary with callback scheduling; the deterministic offline media comparisons are the equality gate. No physical audio or subjective audition. Target author compile/link and independent custody PASS per qa063-foundry-target-custody.md; independent target recompilation NOT RUN. Runtime heap/stack/deadline, board audio, physical and release HOLD. XPT2046 rights evidence pending.

## Changed instruments — PHASESPACE and CHRONOGRID

Independently downloaded both author Windows archives at the freeze; outer SHA256 matched frozen author artifact ledger; both inner sidecars and both CRCs PASS; 38/38 + 36/36 manifest rows with complete file coverage and no aliases in observed paths. Verified all seven packaged source files per instrument against live exact-ref Git blob IDs by recomputing Git SHA1 from extracted bytes; 14/14. Source commit/tree receipts match freeze. This verifies the packaged desktop sources, not the entire target tree.

| Instrument | Author artifact | Outer SHA256 | Inner SHA256 |
|---|---:|---|---|
| PHASESPACE | 15440476249 | c8bd45d5cf7f308d2777c8f2448f4abf70eec878d1f5279efcfdb6d911b413de | 419fc7091a7359bb7a9da559197da6fa6fa0cbf02dc93dfa9647f9b54ba249a6 |
| CHRONOGRID | 15441180419 | 145aee95d6206f43b3219bc225a7f049e71b8de8915ced3f2464182f9e2de8ee | 0ab9947f09b5c33332b3c0fee62a7b290140b02186f82215a0e768ad72d60c04 |

Built from extracted package sources under /tmp/QA064 clean extracted, independent GCC 14.2.0 and Clang 17.0.0:
```sh
g++ -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -pthread "$source/$test.cpp" -o "$out/$test"
clang++ -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -pthread -g -fsanitize=address,undefined -fno-sanitize-recover=all "$source/$test.cpp" -o "$out/$test"
"$out/replay" "$out/media"
"$out/renaissance_test" "$out/renaissance-media"
"$out/desktop_audio_test"
```

12/12 independently compiled executions passed; sanitizer runs clean. No Windows binary was executed in this local Linux batch. Exact stdout highlights (each compiler independently):
- PHASESPACE replay 1,303,267 checks; renaissance 1,404,031 checks; 1,382,190 changed samples; attraction 0.001840 turns, repulsion 0.495782 turns. Desktop audio: coalesced panic, all four occupancies, normal release tail, failed reset, panic during write, held contact.
- CHRONOGRID replay 2,891,693 checks; renaissance 241,215 checks, 212,262/230,400 changed samples. Desktop audio: full/partial queues, panic/transport coalescing, phase reset, ordinary release, held contact, failed reset/write, concurrent submit, epoch wrap.
- GCC/Clang byte equality: PHASESPACE 23/23 standard + 7/7 Renaissance media; CHRONOGRID 21/21 standard + 3/3 Renaissance media = 54/54. Windows author package media vs local GCC: 44/44 exact bytes across both instruments. Renaissance media not present in those Windows archives, so cross-platform comparison of those 10 files is NOT RUN.

Disposition: both independent native and desktop-package custody PASS; independent original/rebuilt Windows graphical/WinMM execution and target receipt custody remain pending. No physical/release claim.

## Continuation

No source defect found in this batch. Next: independently reproduce XENOBIO, MEMBRANE and PHOSPHOR changed source and SPECTRAL MOUTH speech delta; stage pinned independent Windows original/rebuild campaigns for changed instruments only, then target receipts and cumulative disposition. Do not rerun accepted #17/#39/#40 or QA063 foundry. Keep #41 Draft/HOLD; do not infer promotion authorization.
