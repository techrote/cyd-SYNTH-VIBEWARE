# QA074 — independent HYBRID061 target evidence and capture corrective reproduction (2026-12-01)

Claim #7 comment 7326962598; QA parent dd939b395b11f2ee7f28285c9fb36fb4d9341f56. No integration source, accepted baseline, firmware or automation mutation.

## Diagnostic target evidence

#43 remains Draft/HOLD at d958610128473f13875a8a3c5d16e1ae02a505b5. Exact diagnostic source 16ddfd868b8e1444d6a813120e89d2867c82e44e / tree 7ea226c50cebe670d3b5136b174164f7fe198f4e; source multi_main.cpp blob 4cf291232ea8bd04db0cefd029c78ffd101835eb. Author run 46718136345: actual target jobs 142895808988, 142895808108, 142895808856, all success with exact source check and compile/link steps. Baseline #39 688975bed21fc2fbfca3663d9d48540d600f5aa4 / tree 365cd08bed5b8eadd39c5aa6f8553010635a3f9d, run 46429082904.

Downloaded all six actual archives independently. Verified outer SHA256 from live artifact metadata, ZIP CRC, no duplicate names, three baseline manifest payload hashes per profile (ELF/BIN/map), three diagnostic map byte length and SHA256 receipts, exact source/tree/profile and byte-identical packages.txt for each pair. Diagnostic archives contain only five evidence files, not ELF/BIN bytes. Diagnostic ELF/BIN hashes are reported build receipts, not independently inspected binary bytes. Seven top-level linker sections compared in each of three pairs; static RAM reconciles exactly with reported new build RAM. Flash baseline below inferred from unchanged sections and observed map delta, not a fresh build.

| Profile | Baseline artifact | Diagnostic artifact | Static RAM bytes before/after | Flash bytes before/after |
|---|---:|---:|---:|---:|
| cyd-multi | 15384936249 | 15524991938 | 46552 / 46560 | 739177 / 739361 |
| cyd-multi-field | 15384261645 | 15524896983 | 50620 / 50628 | 845369 / 845557 |
| cyd-multi-field-bench | 15385076229 | 15526691115 | 53100 / 53108 | 848761 / 848969 |

All three .dram0.bss +8, .flash.rodata +48, .flash.text +136/+140/+160 respectively; .dram0.data, .iram0.vectors, .iram0.text and .flash.appdesc unchanged. Diagnostic archive SHA256 in above order: 4718d12273ce607c334deae28f03f10a146895865d6a7f52b629c9070ad30e53, cea6841d7afb7f0602a09f2cb70ec2bab1c87eff72b1799ef17b95cfbe76760f, 872bf36d4c7654eaf7be761e2db34a76b3990a0c83f5d305519dfb6e8626ca61. Baseline archive SHA256: f306fb3b56d304ee55dc13f8deffe6231ce0ea3e79f29edd9273023169ba370c, ce4476106216b864a3b7a22b1c096438d83d0e3c7c04b90da11378bff25acb53, c8dfaf82b8f40447bb837e748b887c5f9c9bec8f87e1631a9d4f58a995e07d2e.

Source review against #39 confirms every original multi_main.cpp line retained, with added control-loop timestamp, advisory busy/age/queued-mask status and invocation only on status path. No callback ownership transition added. The observation is not an atomic radio trace; no claim of deadline/RF/audio or stuck-callback recovery. Six diagnostic dependency blobs (cluster.hpp, field_av.hpp, firmware/platformio.ini, link.hpp, multi.hpp, multi_field.hpp) match #41 exact handoff 8666e662ab52c7d0f01545c3ca2b9baaeab5e313. Author compile/link PASS, independent archive/map evidence PASS, independent target recompilation NOT RUN, independent modeled adapter execution NOT RUN in this batch, physical HOLD. Scoped diagnostic overlay can be staged by Integration for combined qualification, not unconditional promotion.

## Corrective capture tools

HYBRID073 corrected payload c51eefb73917ffda895d70aaba8485c3602ab4fb, builder successor 9241fa851c07d368dfada8d918a77adf9599af3e, overlay manifest fe4c51e78537486f4f7329ad2aabf44bf29a6f59. Compared builder successor to 69691b90efb1917746d73660f6bee3e51417b89e: exactly seven cluster paths changed in two commits, no firmware changes.

Re-downloaded original #42 archive 15519766916; outer SHA256 a8c71374f651d852dfe634e420f6ad7d2dc909fe2c9c3e18a96dc4c42d8d0a03. Extracted its actual inner owner-capture.zip under a spaced path. Applied the two exact source deltas locally and verified computed Git blob SHA1 against freshly fetched corrective source:
- transport_pair_compare.py cd59c9613235392b47ab53b729cb6b8c2f5a9055
- field_campaign_capture.py c4c16c74abaa43b4754245cced17848beee0d300

Dependencies bench_capture.py and transport_capture.py remain at prior QA073 verified identities 8ff939338ae7db916a309390e46df33f99e861e3 and dbba07bcfcd4b63f0314f97fc2936575fbbee988 respectively. This is exact two-file corrective execution using original package fixtures, not a rebuild of the new 26-file ZIP or its updated test modules.

Independent new synthetic controls: all six unordered pairs of four named transport arms tested with duplicate raw bytes under distinct paths; each returned exit 2, explicit duplicate raw capture error, no report written. Distinct-arm positive fixture accepted with four distinct digests. Field campaign valid fixture accepted; root duplicate, nested arm duplicate, escaped-equivalent root key, nested worker duplicate each rejected with duplicate manifest key error. 10/10 negative cases and 2/2 positive controls PASS. Existing seven original focused test methods also PASS (python -m unittest -v transport_pair_compare_test field_campaign_capture_test, 2.975 s). No device access. Both QA073 provenance findings closed at exact corrected source scope. Distinct digests still do not establish independent acquisition or authenticate board identity.

Recommend scoped optional offline-tooling staging of the corrected source, subject to independent corrected full ZIP and combined overlay verification; new Windows execution NOT RUN. Do not adopt stale #42 binaries or reports as corrected evidence. No integration self-certification.

## Continuation

#17 bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774, #39 688975bed21fc2fbfca3663d9d48540d600f5aa4, #40 b9f86bd0d0a1b456bffebd0afb88fb6a0f66da39, #41 8666e662ab52c7d0f01545c3ca2b9baaeab5e313, #42 389285b129f75f8345c00f38cd4d825059a5ceb6, #43 d958610128473f13875a8a3c5d16e1ae02a505b5 all unchanged at final read. Main base bf08fb5a38a7fa692026af3bfb08943fb72506ef unchanged in #17 readback. No repeat predecessor campaigns. Cumulative private wrapper byte access remains outstanding, as do independent combined overlay execution, corrected full package reproduction, speech correction, rights/physical/release/mainline gates. Integration owns staged successor; QA owns independent disposition. No merge/flash/release authorization.
