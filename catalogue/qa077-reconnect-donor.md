# QA077 — independent reconnect donor admission, 2026-12-02

Claim #7 7330998001. Qualification-only Draft #45 exact head 9d26a73fd3dd227cc5d8c9d2b818ade790f641d5; functional donor 2acec916fbbdd88e3fcb2c68c07e1ad5e7391f75 / tree b806f8599d1c9cf7e81b515902f79d3d6f1ef314. Donor vs 6cf297f13ea216cbbc93c0db2958fa6e5406410c: 4 commits ahead, only cluster/link.hpp (+8 lines) and cluster/link_rejoin_test.cpp (+62). #45 adds one qualification workflow, not runtime code. #44 remains 1ba604aa48e87327b0bee47f94cd2fdfeb26bcde.

## Independent native differential execution

Reconstructed exact connector source into a directory with spaces. git hash-object verified cluster.hpp 59cbadad54211dda93258ce4cfb46a33f53f2932, corrected link.hpp c782c5a24971920ef08f28c2c8971a1f038e62b9, predecessor link.hpp b6405ea1384219cba50918421c40581731e8a2f2. Independent fixture qualification/qa077_rejoin.cpp blob 1b835fa331a6bc1765eeee6da08082965f954cea matches executed source.

Commands in source directory, with fixture copied there:
```sh
for cc in g++ clang++; do
  "$cc" -std=c++17 -O1 -g -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie -I. qa077_rejoin.cpp -o "qa-$cc"
  "./qa-$cc"
done
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -Iold qa077_rejoin.cpp -o old-qa
./old-qa
```
old/ contains original #44 link.hpp and identical cluster.hpp. Actual GCC 14.2.0 and Clang 17.0.0 each PASS 240 varied-workload trials, 720 exact completions, clock wrap, malformed capability, canceled discovery, duplicate READY/result, deadline 29 vs 30 ms. Old control exits 1, FAIL rejoin during fallback. No sanitizer reports. Corrected source completes local once and re-admits peer for next work; no actual RF/audio/timing claim.

## Hosted and custody evidence

Run https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46772774504 all 14 jobs success (2 native, 12 target). Actual Windows MSVC 19.52.37029.0 job 143090330509 and Linux GNU 15.2.0 job 143090331185 logs inspected: exact source guards, reconnect 160 cycles and multi 2406 checks, CTest 2/2 each. Independent Windows execution NOT RUN. Both actual native log archives and all 12 target evidence archives downloaded and independently checked outer SHA256 vs metadata, CRC, source and tree. Each map actual bytes match inner SHA256, .dram0.data + .dram0.bss reconcile to reported static RAM. ELF/BIN absent, hashes are receipts only. Native evidence archives: 15552637337 Windows, 15552831898 Linux.

| Profile | Artifact ID | RAM bytes / 327680 | Flash bytes / actual capacity |
|---|---:|---:|---:|
| cyd-lan | 15553811212 | 45968 | 766905 / 1310720 |
| cyd-coordinator | 15553572057 | 45608 | 764209 / 1310720 |
| c3-worker | 15553547710 | 39532 | 720144 / 1310720 |
| cyd-dual | 15553253412 | 50172 | 845157 / 3145728 |
| cyd-multi-field | 15552956919 | 50620 | 845373 / 3145728 |
| c3-lan-worker | 15552677173 | 39892 | 722030 / 1310720 |
| cyd-field | 15552617510 | 50020 | 843585 / 3145728 |
| s3-lan-worker | 15552358387 | 45464 | 690201 / 3342336 |
| s3-worker | 15552298759 | 45072 | 687233 / 3342336 |
| cyd-multi | 15552143546 | 46552 | 739185 / 1310720 |
| cyd-worker | 15551998911 | 45560 | 735437 / 1310720 |
| cyd-multi-field-bench | 15551249270 | 53100 | 848757 / 3145728 |

Artifact URLs are run URL + /artifacts/ID. Target author compile/link PASS, independent artifact/map custody PASS, independent target rebuild NOT RUN. Scope is donor, NOT combined #44. Three multi profiles are 8 RAM bytes below QA076 #44; #44 diagnostic overlay is absent from donor, so do not claim reconnect reduces resources. PlatformIO configuration exact identical donor/#44 e0c971cad9345286a8727a68025abe23e7a15dc5; cluster.hpp and multi.hpp exact identical; #44 predecessor Link as above. Remaining 13 profiles not newly qualified. Runtime heap/stack/deadlines unknown.

## Disposition and continuation

Scoped PASS: independent Linux reconnect differential, author Windows/Linux replay, author twelve target compile/link and independent archive/map verification. Recommend Integration stage only the two changed paths on separate pinned cumulative successor to #44, preserving diagnostic overlay and frozen predecessors; require combined exact source guards and relevant combined qualification. Not a merge approval. No duplicate runs of frozen green campaigns.

PLATFORM preliminary source review: read exact staged-TU author receipt and runner at 999f96cd37e639406f7ac14301c0cc48ce37bf32; run_stage.py pins 10 staged files, 3 mocks and 2 inherited fixtures and adapts to actual staged main.cpp, with sanitizer execution and RGB565 checks. qualify_target.sh explicitly requires separate fresh work, disposable SDK, checks source pins and retained assertion/IRAM screen, distinguishes missing Clang as NOT RUN. Independent full staged reconstruction/run not performed here; no target admission yet. Next reconstruct actual staged inputs and run existing runner, then disposition exact batch. Do not claim cache safety or electrical isolation.

Private 16-instrument wrapper and new private #44 cluster companion require authorized original-byte transfer from Integration/owner, not fresh assembly; existing individual evidence unchanged. Speech DC corrective successor pending. Rights, physical, release and mainline HOLD. No automation, candidate branch, release or physical changes.
