# QA065 — independent changed-instrument native and package qualification (2026-12-01)

Scope: #41 implementation freeze 8910642fbe42907469be32d302ebf8e15844fee2 / e585e42c71091b0d62353d510df1f5322d8ffac5; handoff 8666e662ab52c7d0f01545c3ca2b9baaeab5e313. Live #17 bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774, #39 688975bed21fc2fbfca3663d9d48540d600f5aa4, #40 b9f86bd0d0a1b456bffebd0afb88fb6a0f66da39 and #41 handoff unchanged at intake, all draft. Claim #7 comment 7311748277. No accepted predecessor rerun.

## Independently downloaded actual Windows artifacts

| Instrument | Run / artifact | Outer SHA256 | Inner SHA256 | Manifest rows |
|---|---|---|---|---:|
| XENOBIO | 46548676845 / 15439892921 | e967546a6877e33e7eb1fc47a32f4ea85f2102863078caaa958f0423ba4bd547 | f0012707db82da334312e969886cc1aa943f1cb3e362c12ba71eda24efcb594f | 39 |
| MEMBRANE | 46548676626 / 15441240127 | 5a0171fbcc588f9b8a7f00866425e73b2646505c3313e9c9921779f28c00b4f1 | 7f0a1f54c065adafd11e0f1c1b22575889e6fdce577b01a23d9f308d7410189d | 73 |
| PHOSPHOR | 46548676598 / 15440960576 | 7d661af9b5f7e6372a963c71955aaaed6fa8855c8bc3ef77862e1deb97e5bdb9 | f36bdc3ddf6ed0bdb9ce5d71ccda2bb8c36264c534f80c8d471788e3a59c362e | 64 |
| Speech collection | 46548676629 / 15440411498 | 09de1dc3d1615a385d25982ee733881a3b2f144e7bf943c34da958c7e7c8c8a9 | 0a5e82799f303dc70bf65df756b32d7cc782a6227fbc116e9f156d06c070bd0c | 38 |

All four outer digests match frozen artifact ledger; CRC outer/inner good; source commit/tree receipts match freeze. Inner sidecars match where supplied (XENOBIO and speech); other two inner digests independently computed, no sidecars supplied. 214/214 manifest entries verified, complete file coverage excluding manifest itself. All 35 packaged code/config/build source files (XENOBIO 10, MEMBRANE 9, PHOSPHOR 16) hashed locally as Git blob SHA1 and matched remote exact-ref blob IDs. PHOSPHOR clock_sink.hpp intentionally comes from P14 b7ad6410eca359603195634059cb2e9b2cabc4ec:platform/dac-lifecycle/clock_sink.hpp, blob 0cc9887b6325cf79b414d5ef026c4c20946bfbf8; package receipt and remote source agree. Speech contains binaries/media, not extracted source; custody only, native execution pending.

## Independent native tests

Extracted to /tmp/QA065 clean extracted; output /tmp/QA065 output. GCC 14.2.0 and Clang 17.0.0.
Commands per test:
```sh
g++ -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -pthread "$source/$test.cpp" -o "$out/$test"
clang++ -std=c++17 -O2 -ffp-contract=off -Wall -Wextra -pthread -g -fsanitize=address,undefined -fno-sanitize-recover=all "$source/$test.cpp" -o "$out/$test"
```
XENOBIO: replay media-dir, runtime_test media-dir/runtime.ppm, renaissance_test, target_input_test. MEMBRANE: replay media-dir, renaissance_test renaissance-media-dir, board_test. PHOSPHOR: replay media-dir, renaissance_test renaissance-media-dir, board_test, audio_owner_test, desktop_test, split_test. 26/26 actual executions PASS (13 each compiler); no ASan/UBSan errors. 87/87 generated media byte-identical GCC vs Clang, and independently 87/87 GCC vs author Windows archive: XENOBIO 15, MEMBRANE 48, PHOSPHOR 24. No Windows binary executed locally.

- XENOBIO: 36,456,302 ecology checks and 72,000 ecological ticks per compiler, six scenes, exact partition, lease/drag panic, modeled target input and DAC gates. Runtime 576,000 exact PCM; 100,000 FIFO events/publications; GCC reader observed only 1 read, Clang 73,990, so not equivalent interleaving coverage and no TSan or hardware claim. Core 1256 B, runtime 5248 B on host.
- MEMBRANE: strike and rub each 576,000 exact PCM, prepared scenes 12 and 1,728,000 partition samples; 30s stress, measured pin damping and stretch causality. Board model strike/rub each 57 frames and 96,000 PCM. Host engine/panel/board 648/1112/1808 B.
- PHOSPHOR: six base and six cavity scenes, 864,000 split PCM and 20,736,000 exact split pixels, topology changed 490,282 PCM and 276,030 field values; free escape 9,002,944 vs closed 0. Split test 1,152,000 exact PCM and 110,592,000 RGB565 pixels, 200,000 concurrent publications, panic/restart. Modeled board panic 3072 exact silent samples and desktop panic 2400. Host engine/split/board 12632/12800/25504 B. No physical timing inferred.

## Speech package PCM spot check

Actual five 24 kHz mono int16 WAVs independently decoded from verified archive. Mean PCM counts / absolute peak / RMS: baseline +0.0853 / 7366 / 1445.238; complete-paged -0.4501 / 7746 / 1879.172; corpus -0.4371 / 7535 / 1841.622; free +0.3999 / 8276 / 2623.630; painted +0.0745 / 7527 / 1578.450. These are author-generated media numerical checks, not independent actual-core execution or subjective audition. Native speech source reproduction remains pending.

Disposition: XENOBIO, MEMBRANE, PHOSPHOR changed revisions native and package custody PASS; speech package custody PASS, native NOT RUN. Independent Windows graphical/target gates still pending, #41 overall HOLD. Next: independent speech exact-source execution and changed-instrument Windows/target receipts. Direct local git clone DNS failed; connector blob and artifact access succeeded. No new CI or integration writes; no merge, release, physical or automation changes.
