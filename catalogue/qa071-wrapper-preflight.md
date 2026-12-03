# QA071 — cumulative wrapper admission preflight (2026-12-01)

Claim #7 comment 7321662003. QA base 37f80ac0e1ca33553c7e478bc299ba81a9cd69e7. Integration handoff #7 comment 7321157722 identifies the private 144088838-byte, 600-file wrapper, SHA256 7189b2c9abaf28a32c78450b184db66536baf0342d0a0af6415e7607c77f461c; detached integration receipt 39140efdd3e155ebeeac5f3b42e40b71d32d4e01. Library title search and recent ZIP listing did not surface exact attachment; no permitted cross-worker upload route identified. Actual wrapper byte custody, extracted convenience tree parity, and launch-path verification remain BLOCKED/NOT RUN. Do not infer PASS from author hash. No reassembly or repeated CI.

## Fresh independent evidence
All 13 intended original artifact IDs and SHA256 pins read from live Actions metadata, unexpired at inspection; eight Renaissance author digests agree with committed ARTIFACTS-8910642f.json. Four PORT artifacts are from #17, VECTORFIELD from #39. The latter five expire 2027-02-28; the first eight 2027-03-01. Metadata is not downloaded bytes. Direct GitHub compare #17...8910642f returned 177 changed files, 157 commits ahead/0 behind, no PORT or shared platform paths; #39...8910642f returned 98 changed files, 98 ahead/0 behind, no cluster/shared platform paths. This is changed-path evidence only, not proof of transitive dependency identity. No claim that predecessor binaries were rebuilt from #41.

## New executable QA tool
qualification/qa071_wrapper.py checks exact size, outer SHA256, file count, CRC and exactly one occurrence of each independently pinned original archive by content digest, independent of outer wrapper filename. Includes conservative checks for unsafe Windows ZIP member names, full-path aliases, symbolic links and file/directory conflicts. It lists other ZIP members for later inspection rather than silently treating them as accepted originals. No extraction or executable launch. Not a complete Windows filesystem security or rights audit. Exact tested script SHA256 46ba2d779ec45e72c80c816dcb669051bf1b7640ee893d39fbf413900d0ce0ca, Git blob 4b6c54f83727f1d4e3a54d7884a90cfa0e2bce6a.

Local Python execution: python qualification/qa071_wrapper.py --self-test — 10/10 synthetic methods PASS (valid, missing, substituted, duplicate original, duplicate pins, case alias, unsafe paths, file/directory conflict, wrapper SHA mismatch, wrong count). These are synthetic harness tests, NOT actual candidate execution. Independently authored harness remains provisional pending separate review.

When actual private bytes become available:
    python qualification/qa071_wrapper.py "CYD-VIBEWARE-16-private-audition.zip" --pins qualification/qa071-wrapper-pins.json

Then independently compare convenience-tree bytes and launch mapping against the 13 originals, not only embedded receipt, and disposition wrapper. Existing QA070 constituent acceptance and predecessor pins unchanged. Shared speech DC corrective owner #36, rights, production endpoints, physical, independent target rebuild, release and merge HOLD unchanged. No automation changes.
