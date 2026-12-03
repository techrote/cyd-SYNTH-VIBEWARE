# QA078 — combined reconnect and TX diagnostic, 2026-12-02

Claim #7 7332116644. #46 exact head 8ef7be72ff74c8522f2fe902fbc4225744bd1e38 / tree a424d3915236658a5c884825d5333d39336c8450, #44 base 1ba604aa48e87327b0bee47f94cd2fdfeb26bcde. Compare: exactly five paths (link.hpp, link_rejoin_test.cpp, CMakeLists.txt, cluster.yml and cluster-target.yml). Git tree readback identifies cluster subtree ffa86bab0f4556482cb38bedb761492b31c19d36. Independent package reconstruction using git add cluster / git write-tree / git ls-tree exactly reproduces that subtree, 100 files. Link c782c5a24971920ef08f28c2c8971a1f038e62b9, reconnect test 61ce7b2ad0fef7807b460b1d50fd61fa35ff3fc5. P14 clock_sink.hpp raw blob 0cc9887b6325cf79b414d5ef026c4c20946bfbf8 matches receipt. No changes to candidate.

## Combined functional reproduction
Actual Windows companion native-source.zip and p14-source.zip extracted into directory with spaces. Unmodified diagnostic script reproduces hosted failure: raw source pin mismatch: link.hpp (obsolete b6405ea1384219cba50918421c40581731e8a2f2). Independent LOCAL copy only replaces that one expected literal with independently verified exact donor blob c782c5a24971920ef08f28c2c8971a1f038e62b9. All six pin checks remain. Original guard failure is retained, not waived; Integration owns actual workflow/source correction.

Commands from extracted root:
```sh
python cluster/multi_tx_diag_test.py --sanitize # expected nonzero at link.hpp
sed 's/b6405ea1384219cba50918421c40581731e8a2f2/c782c5a24971920ef08f28c2c8971a1f038e62b9/' cluster/multi_tx_diag_test.py > cluster/qa078_local_diag.py
for cc in g++ clang++; do
  python cluster/qa078_local_diag.py --sanitize --cxx "$cc"
  "$cc" -std=c++17 -O1 -g -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie cluster/link_rejoin_test.cpp -o "rejoin-$cc"
  "./rejoin-$cc"
done
cmake -S cluster -B build -DCMAKE_BUILD_TYPE=Release -DCLUSTER_CLOCK_SINK_INCLUDE="$PWD/platform/dac-lifecycle"
cmake --build build --target cluster_link_rejoin cluster_reaction_producer cluster_desktop_waveout_test cluster_multi_test -j4
ctest --test-dir build -R '^(cluster_link_rejoin|cluster_reaction_producer|cluster_desktop_waveout|cluster_multi)$' --output-on-failure -V
```
Actual GCC 14.2.0 and Clang 17.0.0 both PASS 534 diagnostic checks/12 cases, five READY admission scenarios/160 loss-rejoin cycles, exact completion accounting. No sanitizer report. Four clean CMake CTests PASS: multi 2406 checks (zero/one/two-node workloads); producer 52301 checks, 51200 ordered samples, 46996 nonmid; desktop modeled VECTORFIELD and REACTION each 7/7 driver scenarios and 8/8 exit dispositions; reconnect as above. Scope: independent Linux, modeled SDK/audio; no physical RF, timing, production playback or independent Windows execution.

## Hosted and package custody
Native run https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46788441926: 3/4 jobs success, sanitizer job 143144375432 failure at stale Link pin (actual logs inspected). Windows job 143144375675 actual logs: full 27/27 CTests and 3/3 clean extracted replay PASS; 25 rebuilt EXEs (23 consumer). Windows archive 15561405569 outer SHA256 f4089661cccb8a0cbaa0327c0c13e463c8ffd9c64c76472f1f836556ac99bbc2; inner digest and CRC pass, 62 manifest hashes, 23 actual x64 PE32+ headers. Gallery 15559982721, outer digest ee42174931e0c86f056a7890fec4b4b873d49473226181c260794f54782a7f6f, 9 manifest hashes and 9/9 actual byte comparisons with Windows gallery pass. No fresh independent media regeneration claimed.

Target run https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46788441866: 12/12 jobs success. All 14 total downloaded outer archives' SHA256 matched live artifact metadata and CRC passed; all 12 target source commit/tree/subtree receipts exact; each actual map matches inner SHA256 and .dram0.data + .dram0.bss independently reconciles to build.log RAM. ELF/BIN absent, receipts only. RAM denominator 327680. Flash denominators actual per profile.

| Profile | Artifact | RAM bytes | Flash used / capacity |
|---|---:|---:|---:|
| cyd-multi-field | 15561330257 | 50628 | 845533 / 3145728 |
| cyd-worker | 15561195480 | 45560 | 735437 / 1310720 |
| cyd-coordinator | 15561050168 | 45608 | 764209 / 1310720 |
| c3-lan-worker | 15561045000 | 39892 | 722030 / 1310720 |
| c3-worker | 15560424558 | 39532 | 720144 / 1310720 |
| cyd-multi | 15560359544 | 46560 | 739369 / 1310720 |
| s3-lan-worker | 15560319809 | 45464 | 690201 / 3342336 |
| s3-worker | 15560164661 | 45072 | 687233 / 3342336 |
| cyd-field | 15560149765 | 50020 | 843585 / 3145728 |
| cyd-multi-field-bench | 15559967869 | 53108 | 848957 / 3145728 |
| cyd-lan | 15558859414 | 45968 | 766905 / 1310720 |
| cyd-dual | 15558664949 | 50172 | 845157 / 3145728 |

## Disposition
Scoped PASS combined extracted Linux replay, adapted independent diagnostic, author Windows native/extracted replay, cross-platform gallery custody, 12 author target builds + independent map custody. Overall #46 HOLD until Integration corrects the exact diagnostic source pin and obtains scoped hosted sanitizer success; no need to rerun the 12 unchanged green target builds solely for a test-pin change if exact runtime input equivalence established. Independent target recompilation and Windows execution NOT RUN. No merge approval, target install, physical or release admission. Remaining: PLATFORM exact staged-TU 999f96cd independent execution (not run this invocation), speech #36 corrective admission, private audition wrapper authorized original-byte transfer; rights/physical/release/mainline HOLD. No automation change.
