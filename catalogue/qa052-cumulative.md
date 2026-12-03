# QA052 — formal QA051 cumulative software disposition (2026-11-30)

**ACCEPTED within demonstrated software scope**: #17 bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774, tree 07f3a687a465bc8a99d05c30409d7ab0fd462073. Draft/HOLD for owner exact-head merge/release authorization and physical gates. This is independent QA, not integration implementation. Historical QA048 a4ceda14 and standalone QA049 R1R4 remain frozen; no repeated testing.

## Executed evidence

Independent QA source c3a1ef10d5a61507032fff8610984d0b54426e8d, run [46356262571](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46356262571). Recovered actual job logs, downloaded both nonexpired disposition artifacts, SHA-256 matched API metadata AND actual upload logs, ZIP CRC verified. Local Python zipfile/hashlib/json verification: eight named PASS statuses, nine target source/tree receipts, 63/63 SHA256SUMS entries and exact per-profile manifest coverage, nine nonempty linker maps, nine PASS entries in profile-status.tsv, no installable firmware members. No CI dispatch or rerun in this rotation.

- [Windows job 141640949026](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46356262571/job/141640949026), [artifact 15347889469](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46356262571/artifacts/15347889469), outer SHA256 3452d2b6f534b8ef508bf11444ccbf231dd9f6098fe628cfbb9fe79eee2c75d1.
- [Target job 141640949324](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46356262571/job/141640949324), [artifact 15348354380](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46356262571/artifacts/15348354380), outer SHA256 51640c012bebb8797a394b9105ec46a42bb45d8dc42f4921ddd6d6ae89f3b709. PlatformIO 6.1.18, intelhex 2.3.0. Maps and receipts only, no firmware authorization.

| Instrument | Author artifact ID | Independently executed inner SHA-256 | Manifest | Windows |
|---|---:|---|---:|---|
| PHASESPACE | 15347700124 | e81eed80932d863bb656bba8291ea4368f4088cd7d4a358130fd572f8da12970 | 36 | PASS |
| CHRONOGRID | 15347048476 | e74019935b840dd53a5b1555cf84c88474b3d14d743065e7e5fb80b2259f1689 | 34 | PASS |
| Xenoresonator | 15347108149 | 3dac1cd53e9dac42c71471bc5e3b957acf666c51bd1dc20326cb08de493f436a | 29 | PASS |
| Ecophon | 15347088910 | e7c190c862cfb97c2d20e6ae0738017ed06627aa705e2b8fa152077862f6dca1 | 34 | PASS |
| XENOBIO | 15347436823 | d14c300fa19214b3a63b0127e68be2d4aeb6108138556881ba72ca23a165363b | 36 | PASS |
| PHOSPHOR | 15346774462 | b066f7410c7b3e3d89e646fff80fe212495bdd97f94dbb79f65c9022218d6cb1 | 50 | PASS |
| Grimoire | 15347476569 | 77dd4d14e551132f4f54c970a340553511821f9594723466034fcc46d15e3974 | 54 | PASS |
| Chronomorph | 15347555478 | 0116dbfc1c89822dec0d0cb320f97c887ba87fbc0b61a51a390efe6cb94ac365 | 26 | PASS |

Actual Windows harness verified 299/299 complete application manifest entries, source identities, extracted spaced-path smoke and exact PCM/frame reproduction. PHASESPACE and CHRONOGRID clean extracted MSVC rebuild/CTest; PHOSPHOR extracted SDL application and replay rebuild, three independently authored production SDL graphical event paths PASS (continued held-contact inhibition, fresh-contact restart), board modeled three paths/3072 silent samples and desktop modeled three paths/2400 silent samples. PORT extracted teardown 21/21 modeled scenarios. Grimoire prior independent focused admission QA050 preserved; fresh integrated smoke/replay/register tests PASS. No physical audio endpoint failure injection or subjective listening inference.

| Target profile | Static RAM bytes | Flash bytes | Independent |
|---|---:|---:|---|
| cyd-phasespace | 27632 | 378913 | PASS |
| cyd-chronogrid | 25392 | 374397 | PASS |
| cyd-xenobio | 30808 | 374673 | PASS |
| cyd-port-xeno | 24876 | 385389 | PASS |
| cyd-port-chrono | 26072 | 349033 | PASS |
| cyd-port-ecophon | 28704 | 351445 | PASS |
| cyd-port-ecophon-timer | 29248 | 342149 | PASS |
| cyd-phosphor-frontpanel | 45376 | 350049 | PASS |
| cyd-grimoire-frontpanel | 34432 | 340197 | PASS |

Static budgets 327680 RAM / 3145728 flash; no claim of measured runtime heap, stack, DMA or binary reproducibility.

## Owner distribution and boundaries

Consume [INTEGRATION051 owner distribution receipt](https://github.com/techrote/cyd-SYNTH-VIBEWARE/pull/17#issuecomment-7269735064). Existing private ZIP CYD-VIBEWARE-eight-instrument-bf4a9dff-QA051-private.zip, 30845090 bytes, SHA256 a3f2a6af478a52f975e2dd6502aa3fd9df75d7c8f995878544ddc0a1ebca03ea. Integration reports 307 untouched application payloads, 311 wrapper checksums and 312 extracted files; no duplicate assembly. QA independently verifies the original inner identities above via actual QA execution, not the wrapper bytes (not accessible in this run). Private audition accepted for those exact qualified inner payloads; wrapper custody conditional on matching the integration receipt and payload manifest. Combined ZIP not separately executed on Windows. Owner subjective audition NOT RUN. Public redistribution/rights and release not authorized.

| Gate | Disposition | Next owner |
|---|---|---|
| Exact-head author workflows | PASS 10/10, predecessor receipt | INTEGRATION |
| Independent Windows eight | PASS / ACCEPTED | QA closed |
| Independent nine-profile compile/link | PASS / ACCEPTED | QA closed |
| PHOSPHOR held Panic correction | PASS / ACCEPTED | QA closed |
| Original application archive custody | PASS | QA closed |
| Private wrapper custody | Conditional on verified receipt; wrapper bytes not rechecked here | INTEGRATION / owner |
| HYBRID R1R4 standalone 92ced286 | PASS scoped, QA049 frozen | QA closed |
| Explicit cumulative HYBRID | NOT RUN; full cluster overlay ee5530707d57a2fd98dd95515e4cc10ba63c6947 (cluster tree 21f98c9b6290d989569e1a5f59d8622168d45d15) | INTEGRATION then QA |
| Production DAC/DMA/endpoint | BLOCKED / NOT RUN as applicable | PLATFORM / owner |
| Physical target / RF / audio | NOT RUN / HOLD | owner |
| Mainline and public release | HOLD; exact-head owner decision required | owner |

Next: preserve bf4a9dff, present exact-head software-only decision to owner, then INTEGRATION owns separate full cluster candidate; QA independently qualifies changed inputs/gates only. No historical reruns, merge, release, flash or integration edits. QA temporarily input/owner-blocked after this disposition, not permanently exhausted.
