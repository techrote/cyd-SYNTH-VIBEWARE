# QA082 — known checkpoint transport loss — 2026-12-02

Claim #7 comment 7336369170. Main bf08fb5a38a7fa692026af3bfb08943fb72506ef. Preserve #49 QA081 c9c50cb07b3d62304b30e1e68efccd4f9b79c43c. Donor 9d3efec06f94216dbdb1c7e035450addf411e1c6 tree 72250d00965f25bca2d21e51ad020008c03c3cd4; #50 qualification head eceda7da4a2407b27c72662bed6d5e10205e128c differs only by new workflow. Compare confirms three donor paths: cluster/reaction_view.hpp, cluster/firmware/src/checkpoint_main.cpp, cluster/checkpoint_udp.cpp.

## Independent actual execution

Downloaded #49 original Windows artifact 15571830635, outer SHA256 c4b8c06771f3a6a062b4a809d01d62c7a637a336075212a2edaa4ccd90783855. Extracted nested native-source.zip in paths containing spaces, git add/write-tree gives e1618b5488f4e4b2830bf1046d25027b0b5e30e7, exact accepted cluster tree. Applied the small donor header and firmware adapter changes, Git hash-object matches repository blobs fc2274ae148e59f3a3b2690f25c0d6941a693b67 and b2c6f7dd6bee922650b93b7ccf3e262408e37da0. Independent new witness uses exact header, not donor test implementation. Adapter reviewed: connected-to-offline transition stops UDP before notification; offline receive returns, control step follows, worker cancel path retained.

Reproduce using exact candidate cluster includes and qualification/qa082_loss.cpp:
```sh
for c in g++ clang++; do
  "$c" -std=c++17 -O1 -g -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -I"$donor/cluster" qualification/qa082_loss.cpp -o "/tmp/qa082-$c"
  "/tmp/qa082-$c"
done
g++ -std=c++17 -O2 -DQA082_PREDECESSOR -I"$base/cluster" qualification/qa082_loss.cpp -o /tmp/qa082-old
/tmp/qa082-old
```
GCC 14.2 and Clang 17 actual sanitizer execution both PASS six independent scenarios. Original predecessor fails immediate known loss (exit 1), no sanitizer suppression. At three starting clocks (0, 0xffffffb0, 0xfffffffe), saved tick5, presented tick7, complete but not admitted checkpoint tick8: known loss one modeled ms after snapshot, saved state intact, pending complete checkpoint discarded, both stale high-water sequences refused; repeated notifications across 50 bounded slices preserve frozen image and exact tick7 state. Fresh tick8 snapshot cannot resurrect complete transfer; tick9 checkpoint admitted with exact parity. Explicit manual local remains disabled. Separate cold loss without checkpoint counts once and rejoins. No physical timing claim.

## Hosted Windows and two target profiles

Actual run 46819717606 success 3/3, jobs 143250120754 native, 143250121212 ordinary panel, 143250121126 digital panel. All three actual downloaded outer ZIP digests match Actions metadata, CRC clean, source commit/tree receipts match exact donor. Windows artifact 15575291565 SHA256 9b4976bc3664242d4215ae02727bea7a63cda686b1280156aa1702ba6fd021a1: actual replay log 2/2 CTest PASS, policy explicit and lease paths each 100 slices; all four actual UDP loopback modes PASS, fault modes show loss/rejoin/catchup, final seq80. Gallery metrics preserved, no graphical or extracted Windows rerun implied. Independent Windows execution NOT RUN.

Ordinary target 15575016825 SHA256 f7b1e42353716ebaf599acea91a9b394c40295a79858d47fd7d582d8fce2686d; map df7f642a435f945952e869e4cc6d892b02270c69f79a377750d8c25b3bbe6c5b matches SHA256SUMS. DRAM 0x617c+0x10198=90900, flash 829201/3145728 (predecessor 829205; -4 B). Digital target 15575725206 SHA256 41a9d50f73d24a5dcf487d5a11ffa02927cb991a0ef67c0ed698e179e0624c54; map 66872a1e6992a4a615e5f707294e0ec6ea21c65b829fdcfc5c313b77b61f0fd8 matches receipt. DRAM 0x618c+0x109c8=93012, flash 833205/3145728 (predecessor 833193; +12 B). Static RAM unchanged on both. Digital P16 receipt d33fbb23e5297871c1e6a8a51c022a6ade453024/blob 5bfd4df2805da51e57d17aa7f483e0403389c092. Both build logs actual SUCCESS, PlatformIO 6.1.18, espressif32 6.10.0, Arduino 3.20017.241212. ELF/bin absent; listed hashes not independently verified. Independent target recompilation NOT RUN.

## Disposition and continuation

Scoped donor native policy PASS, author Windows/target PASS with independent custody review. Recommend staged admission of exactly three donor paths on frozen #49, not qualification workflow or branch wholesale; combined affected replay/two target builds required, no full matrix rerun. Physical known WiFi loss and rejoin timing remain NOT RUN, no deployment. PLATFORM owns newly published cache analysis (#2 comment 7335769772); review its exact evidence separately, do not duplicate owner analysis. Speech correction and original private cumulative wrapper transfer still outstanding. No unauthorized merge/release/flash, no new CI or automation changes.
