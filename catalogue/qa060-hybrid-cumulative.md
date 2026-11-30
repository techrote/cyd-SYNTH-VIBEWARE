# QA060 — cumulative HYBRID independent disposition (2026-11-30)

**ACCEPTED, scoped software-only candidate; Draft/HOLD.** No owner merge or release authorization inferred. #39 exact source 688975bed21fc2fbfca3663d9d48540d600f5aa4, tree 365cd08bed5b8eadd39c5aa6f8553010635a3f9d, cluster subtree 21f98c9b6290d989569e1a5f59d8622168d45d15. Stacked on frozen QA052 #17 bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774. Live heads verified; #17 unaffected.

| Gate | Disposition |
|---|---|
| Eight-instrument QA052 Windows and nine profiles | Frozen PASS; no reruns |
| HYBRID integrated native author CI | PASS 4/4, run 46429082845 |
| HYBRID author targets | PASS 25/25, run 46429082904 |
| Independent target archive custody | QA058 PASS 25/25 at a9a29cd8c9d741e39e7fc6d0e6423fb635cce3d4; only cluster native workflow changed thereafter; NOT an independent target rebuild |
| Independent extracted Windows | PASS, actual QA059 corrected job 141900468415 |
| Independent extracted Linux checkpoint media | PASS, QA059 GCC 14.2, 1503 checks, 9/9 media |
| Nine-instrument private wrapper | INTEGRATION058 assembly PASS; independent wrapper custody NOT RUN |
| XPT2046 rights notice | Source-only capture reviewed, actual installed capture NOT RUN; release-rights HOLD |
| Physical audio, touch, RF, target timing, flash and release | BLOCKED/HOLD; no physical claims |

## Exact independent Windows execution
QA harness 87bebb83a9883ef9fa14e81e9ebe9985aa2e3b48, run [46433858632](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46433858632), [job 141900468415](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46433858632/job/141900468415). Actual log examined: 62 payload hashes, 77 raw source blobs and exact P14; 3 GDI smoke viewers and checkpoint loopback; modeled driver scenarios 7/7 each VECTORFIELD/REACTION, exit dispositions 8/8 each; 23 shipped executable names plus P14 producer in clean rebuild; 2/2 producer/audio CTests, packaged and rebuilt checkpoint each 1503 gallery checks. Both galleries match original package in hosted execution. Prior QA harness argument failure preserved, not candidate defect. Windows runner output is not physical audio or RF.

Downloaded [artifact 15385622297](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46433858632/artifacts/15385622297) 5,239,134 bytes. Locally verified SHA256 fb5f2f80d081e270537726622a7734b6cb7f1d3d2ac44332b422c59e55921512, CRC, exact 20-entry inventory, source and input artifact receipt (15383082983), modeled lifecycle transcript. All 18 media file hashes match the 9 frozen independent Linux media identities (both Windows galleries). New local command: python CYD-QA060-windows-evidence.py qa059-evidence.zip --negative. Five negative controls rejected: changed outer bytes, incorrect source, missing entry, changed media and missing lifecycle receipt. Script SHA256 dd35bf1a4e22157aab4ceb5c642ce9b13afda1d715b48236ea7be96d2497ecc4; result SHA256 3aba32719e9f301ac9fea2569df7affc97add577698cc41050453bcbed9a3eb5. These are new custody checks, not repeated application runs.

## Notice correction review (separate, not accepted head)
Detached 673c7713184ab3947e67c1cd4edf5e71800def5c changes only target workflow (one call) and integration/capture-xpt2046-notice.sh. Read-only source inspection confirms matching notice blocks in upstream commit d57f64c8b5f2bc5b8d10d121550806eeff7b06d9, header 279bebe8ebe23c001d6592d3e6a1b93de5a0f528 and cpp 3b9bc4077167081af7f0195197b02620df568aae. Independently resolved PlatformIO extends chain: exact 9/9 display profiles match the script's allowlist; other 16 are no-op. Script checks raw installed blob identities and identical notice blocks; additive source-only capture, reasonable for a future packaging campaign. Actual installed-source capture not executed here (local direct GitHub DNS failed). Notice explicitly references development funding notice; do not infer complete rights clearance. Preserve predecessor target evidence; no 25-profile rebuild merely for notice review. INTEGRATION owns remaining capture and rights evidence.

## Owner delivery
INTEGRATION058 reports private nine-instrument wrapper 37,398,943 bytes, SHA256 210a40567323a65a24a982a984ee18a71e8f1b394aba9ea05c185de163d5625b; [receipt](https://github.com/techrote/cyd-SYNTH-VIBEWARE/pull/39#issuecomment-7281602638). Underlying eight plus HYBRID packages qualified; combined wrapper not independently downloaded/executed in this rotation. Request exact wrapper custody when accessible. Keep software promotion separate from physical qualification and release; owner exact-head authorization required. Next QA: wrapper inventory/clean-extraction custody and independent review of outstanding platform cache-edge capture successor or new bounded regression evidence. No changes to integration, no additional CI dispatch, merge, flash or schedule change.
