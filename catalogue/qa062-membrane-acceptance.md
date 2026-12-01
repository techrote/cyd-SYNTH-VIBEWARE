# QA062 — ten-instrument cumulative MEMBRANE software disposition (2026-12-01)

**ACCEPTED, scoped software-only**, #40 exact b9f86bd0d0a1b456bffebd0afb88fb6a0f66da39 / tree 46d33a64ab23467ed3530ebfc69b3885775494d7. Draft/HOLD remains; no merge, deployment, physical or release authorization. Inherit frozen QA052 #17 bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774 and QA060 #39 688975bed21fc2fbfca3663d9d48540d600f5aa4; no reruns. #40 is additive. See qa061-membrane-cumulative.md for native, target and source-custody gates.

Independent QA061 Windows [run 46454638191](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46454638191), [job 141974142952](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46454638191/job/141974142952) succeeded on QA workflow revision 54ccc76c6620fb450e27ba1765f05f6a5fd2c1ce, checked out exact candidate/tree above. Actual logs inspected, not merely job conclusion. 47 payload hashes and 12 raw source blobs checked, clean extracted source with spaces rebuilt via UCRT GCC 16.2.0, strict FP and warnings-as-errors. Six strike + six rub scenes, 576000 partition-exact PCM each, board models both pass, 24 rebuilt media exact. Four original/rebuilt graphical SDL smoke executions (19–20 frames, 4731–4859 nonzero PCM, zero post-panic PCM, differing active/quiet hashes, one empty queue observation each), dummy audio, not acoustic endpoint proof. Two additional board executions from package and rebuild both modes pass.

New local evidence on 1 Dec: downloaded independent output artifact 15396905155, SHA256 f4d795d4f7abbd0239fc2088e62af04bb3647d408a24bc6fd26ae53b3bf8e0b4 matches upload log and metadata; 30 unique entries and CRC PASS. Downloaded original artifact 15394805227 again only for direct comparison against new independent outputs: outer SHA256 34188a2427951ab890e20d65379cf3badc541115f2b2aba5febe38d6346f7788, inner 4c874e8ed79135f3b0d8e94bd83e99e71900d52f61ca3053ec64578a3bdf9ffc, both CRC PASS. Python stdlib zipfile.testzip, hashlib.sha256 and per-file byte equality executed: 24/24 independent rebuilt-media files identical to original media, 12 distinct WAV hashes, 12 distinct PPM hashes. Source receipt and all six text records inspected. No historic native or CI rerun.

| Gate | Disposition |
|---|---|
| Native Linux / sanitizer / additional fault coverage | PASS (QA061, 6 executions, 192 cases) |
| Independent Windows clean extracted rebuild and graphical/dummy audio | PASS |
| MEMBRANE exact target compile/link | PASS author, independent receipt/custody PASS; independent target rebuild NOT RUN |
| Nine prior instrument scopes | Inherit QA052/QA060 only |
| Private cumulative wrapper | independent wrapper byte custody and execution NOT RUN (not accessible); individual packages qualified |
| Physical audio/touch/LCD/RF and release notices | HOLD; XPT2046 notice gap unresolved |

Next: independently qualify changed #41 source freeze 8910642fbe42907469be32d302ebf8e15844fee2, not infer acceptance from #40. Compare handoff 8666e662ab52c7d0f01545c3ca2b9baaeab5e313, assess new artifact and regression evidence; preserve predecessor pins. PLATFORM capture-chain review remains open.
