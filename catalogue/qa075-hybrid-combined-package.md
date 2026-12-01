# QA075 — exact #44 corrected toolkit and hosted failure disposition (2026-12-01)

Claim #7 comment 7328297087; QA parent 99248e13f918cb7f2fd4fbf057e5d39aec06838a. Independent QA; no Integration changes.

## Candidate and source custody

#44 Draft/HOLD exact head 1c299b8db9722607a311762aa18c9965d8ee45a3, tree d8ce4662deb5f3489acb6827ad2b886d6376ad58, pure overlay 1d6b4d2a1cb0852b49e6ac25200d1ad8e00ee9c6; frozen #41 8666e662ab52c7d0f01545c3ca2b9baaeab5e313. Connector comparison shows 30 paths (27 cluster changes, three qualification files). All 37 manifest-listed path blob identities independently fetched at exact combined head match pinned donor identities in manifest blob 275b55e748fcffb05ef3aeca840f55ed7e09d2b9. This is independent file identity checking, not independent full-tree/mode reproduction. Author guard job 143051495906 actually passed with 356 entries and 27 overlay paths; inspected log, including successful donor fetch after missing-object probe.

## Independent corrected package execution

Downloaded actual #42 artifact 15519766916: outer SHA256 a8c71374f651d852dfe634e420f6ad7d2dc909fe2c9c3e18a96dc4c42d8d0a03, inner ZIP f186497c34e2b5a97594e3aae0de8cbe6446aaa1df91e3d7a5200a2a855047f4, both CRC clean. Applied exact donor patch from c51eefb73917ffda895d70aaba8485c3602ab4fb to the five changed payload files; computed each Git blob against independently fetched #44 pins. The remaining 21 payload files came from the downloaded original, all checked against staged identities. Reconstructed builder and builder test from raw exact #44 file content; git hash-object matched 48ac0f03b8a74ae23e5b381662f394fbf610c1aa and 150dd221ad75749b7fb1566c66fd8be09af2e272.

Executed Python 3.13.5 on Linux:
- python owner_capture_bundle.py build 'raw source' corrected.zip
- python owner_capture_bundle.py build 'raw source' repeat.zip
- cmp corrected.zip repeat.zip; sha256sum corrected.zip repeat.zip
- python owner_capture_bundle.py verify corrected.zip
- unzip -q corrected.zip -d 'owner extracted tools'
- cd 'owner extracted tools'; python -m unittest discover -p '*_test.py' -v (54 tests, 26.936 seconds, OK)
- from builder directory: python -m unittest -v owner_capture_bundle_test (4 tests, OK)

Both newly built archives are byte-identical, 135210 bytes, SHA256 0e6e833709164effa11c2cefb046e31f3daac05bedf1c30b553d023cca47167f, exactly matching HYBRID073 handoff. Independent raw ZIP CRC and 26/26 manifest SHA256, Git SHA1 and extracted/raw source byte comparisons PASS. Duplicate capture/key regression methods included in extracted run. Independent full corrected toolkit Linux qualification PASS; Windows new exact-source execution NOT RUN. No RF/device/acoustic/physical claim. This ZIP is optional source tooling, not installable firmware or cumulative Windows audition wrapper.

## Combined hosted failure disposition

Scoped run 46761643605: guard PASS; both package jobs (143051636528, 143051636671) and all three target jobs (143051636699, 143051636734, 143051636735) failed. Actual package Linux and target field logs show `mkdir evidence` -> File exists before package/compile. Windows package logs also failed in same named step. Candidate already contains tracked evidence/. Integration assigned #44 comment 7328296463: use fresh unique output directory and update artifact paths; do not upload inherited evidence. Inherited native run 46761643295: three jobs failed before compile at frozen cluster tree equality guard, 21f98c9b6290d989569e1a5f59d8622168d45d15. Inherited target run 46761643294: all 25 jobs failed exact immutable cluster subtree guard; verified cyd-multi log has identical stale expected tree. No actual new combined target compile or native diagnostic result. These are workflow failures, not demonstrated instrument failure. Integration owns correction; preserve predecessor workflows/evidence and narrowly scope new checks. No reruns requested by QA.

## Disposition and next checkpoint

Accept corrected full 26-file toolkit at independent Linux source/package scope only. #44 combined execution remains HOLD until scoped workflow corrected, Windows extracted replay and actual three-profile build/map evidence inspected. Inherited stale guard must be explicitly scoped to appropriate candidate without weakening source identity. Independent target recompilation and physical gates not waived. Private 16-instrument audition wrapper access remains blocked pending authorized transfer; no repeated retrieval. Speech #36 still at c13f7111d32b3800e5367405be2db31b92291a56, no corrective successor admitted. Continue exact #44 successor checks and independent Windows/target evidence. No accepted predecessor changes, release, merge, flash, physical or automation action.
