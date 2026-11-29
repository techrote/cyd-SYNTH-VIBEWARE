# Integration closure ledger — 2026-11-29, checkpoint 024

Draft/HOLD. No merge approval, physical acceptance, flashing or release. Integration dependency ledger, not the independent QA catalogue. Exact source refs are immutable; moving a branch must not silently retarget a frozen campaign.

## Baselines and successor

- Accepted main: `bf08fb5a38a7fa692026af3bfb08943fb72506ef`.
- Six-app baseline `260098ea439ccd0f34fef26d454e89f31de0720e`: prior QA018 independent Windows and seven target profiles PASS, physical HOLD.
- Eight-app baseline `b3d1fd0a223f7aa7168939f660f2f40dd7ba8955` (tree `1968abe9d549fda37ef49de588ffdeb5dd114f7f`); manifest integration/collection-b3d1fd0.json; ZIP SHA256 `b51935e66f773c7fd876ec6fb661bf6ab83bcfe8eeeb2138bcd1cefcbad1a6ea`. Rechecked 319/319 manifest payloads locally.
- Frozen integration `68dec4783de3914383a0616621d1efd4c1190f94`: ten hosted workflow conclusions success; prior 28-job author pass receipt, not independent acceptance. QA023/024 stays on original pins.
- Successor changes two packaging workflows and this ledger only. Both now package raw committed native source, check its Git identities before and after extraction, clean-build from extracted source in spaced paths, run CTest, rebuilt GDI smoke and regenerated media inventory/hash comparisons. Existing package checks retained. PowerShell/Windows execution pending. #17 remains the single cumulative candidate.

## Dependency order and disposition

Live source heads observed at checkpoint; "contained" means Git compare reports zero ahead relative to the frozen integration, not byte identity of every integration-modified path. All rows HOLD. Author workflow success is not independent acceptance.

| Source PR / exact head | Adoption / ancestry | Evidence and remaining gate |
|---|---|---|
| #11 PHASESPACE `072ede0c2909836f90639d2112ea3786d770795d` | Contained | QA023 missing source; successor packages four exact files and adds clean extracted rebuild/replay. Full independent Windows/target pending. |
| #18 CHRONOGRID `c0a866a71ecf0a6be958a04f9870b92d0a7fe069` | Contained | Same source omission and closure gate. |
| #14 Xenoresonator `7620dacd6e6d68adeb65bf032d3d06ab9bb32948` | Contained with integration repairs | Startup staged blob `0701173bd582632fa27a2938e7b38c14491c415a`; mock only, PORT review/adoption, exact target/QA pending. Legacy DAC HOLD. |
| #19 Chronomorph `e57f1bc20de0924ec976ff6abce7b5cae903f1a2` | Contained | QA023 native reproduced; full integrated Windows/target pending. |
| #21 Ecophon `d353906d58b960fb987b18524d25dfe831078e60` | Contained | QA023 native reproduced; independent integrated Windows/dual-target pending, timer opt-in. |
| #20 XENOBIO `e9b8e8b47a1973d36453fd8f15e0309138da5361` | Diverged, 1 ahead (5 paths) | M4R retained; M5 boot-arm/labeled/target-input author run 46146171930 success; review diff and independent acceptance before adoption. |
| #22 PHOSPHOR `287e1054f89fc62c01c8645ee051a7de92a57d34` | Contained | QA024 native 10/10; author run 46187876159; integrated Windows/target pending, digital-only. |
| #23 Grimoire `208e0fed0d7f8188ccf89023e0510ac1f50e0e13` | Diverged, 3 ahead (13 paths) | M5R3 retained; M6R run 46205567248 success, QA024 native 14/14, independent successor Windows/target pending. |
| #29 MEMBRANE `732573d2647a70490774c24654a9291c5b48e7be` | Not admitted | Author run 46202702201 success; QA023 4/4 native, 3436/1152000 PCM16 one-LSB cross-environment differences unresolved, independent Windows/target not run. Digital-only; no waiver. |
| #16 PLATFORM `2500ac7f6318e05e4c6068f1425cd0d6a6d20269` | Separate shared dependency; no wholesale adoption | Four observed workflow conclusions success (46214875190, 46214875160, 46214875158, 46214875176); P21 independent reproduction, IRQ/analog isolation/physical lifecycle HOLD. Adopt reviewed consumer-specific contracts only. |
| #12 RAG `d63c0f678dd248b5a4329ede50827aee32b0b158` | Separate evidence-only | Review exact claims/provenance before admission; no hardware implication. |
| #10 HYBRID `6cf297f13ea216cbbc93c0db2958fa6e5406410c` | Optional profile, not required by standalone | Author runs 46208307045/46208307035 success; independent QA and serial/control/fallback compatibility before admission. |
| #25 TTS `6a3de390056c85b1fd93b8bdcdbfa1e7a47382cd` | Not admitted | Author run 46196156407 success; independent playable/packaging review and target bridge pending. |
| #15 QA `08c4e6e632a45b7170e2532aa361caa2daa56602` | Independent custody, no integration edits | QA023/024 source and artifact pins; full integrated Windows and nine-profile campaign pending. Coordinate catalogue and qualification adoption with QA. |

QA evidence: [QA023](https://github.com/techrote/cyd-SYNTH-VIBEWARE/issues/7#issuecomment-7248378767), [QA024](https://github.com/techrote/cyd-SYNTH-VIBEWARE/issues/7#issuecomment-7249037607). PLATFORM [P21](https://github.com/techrote/cyd-SYNTH-VIBEWARE/issues/2#issuecomment-7249306119). Startup staged evidence [checkpoint023](https://github.com/techrote/cyd-SYNTH-VIBEWARE/pull/17#issuecomment-7248881524).

## Merge and rollback plan (proposal, not authorization)

1. Close #17 missing-source regression; preserve original archive digests and QA pins. Independently execute exact successor Windows extraction, clean source rebuild and nine-profile target build.
2. Resolve startup review and eligible successor differences on one cumulative branch; isolate unqualified physical changes. Coordinate shared contracts and QA catalogue, pin artifacts and freeze exact full head. No new instrument starts.
3. Present owner one exact-head software-only approval request if policy permits, physical HOLD explicit. Refresh main, required checks and exact head. #11/#14/#18/#19/#21/#22 are ancestors; do not separately merge stale source PRs before the qualified cumulative candidate. Resolve divergent #20/#23 and other branches by exact admission evidence; no implicit supersession.
4. Only after explicit authorization and applicable gates: guarded merge of exact cumulative candidate, verify main tree/source and checks after merge; separately authorized QA/PLATFORM/evidence merges only if exact compatible candidate reviewed. Record final main SHA and source PR dispositions. If postmerge verification fails, stop; propose normal reviewed revert of specific merge, preserving premerge SHA and history. Never reset/force-push or waive checks. No firmware release/flash.
