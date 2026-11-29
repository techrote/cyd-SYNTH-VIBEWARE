# QA036 — frozen software disposition (29 November 2026)

Supersedes QA035's pending combined execution only. Frozen #17 application `2a5985efd6e4cb00d6e59fe65787158b9939cd5d`, tree `e6e6dbff698df7b57145badf4454bae64089c750`, base main `bf08fb5a38a7fa692026af3bfb08943fb72506ef`. No changes to that branch.

| Independent gate | Disposition / evidence |
|---|---|
| Original extracted Windows applications and media | ACCEPT: 8/8, 111 media; run 46255188321 job 141322093133 |
| Clean extracted PHASESPACE/CHRONOGRID source | ACCEPT: 2/2, 44 exact media, same job |
| Nine ESP32 profile builds | ACCEPT compile/link only: run 46255188321 job 141322092795, engineering archive 15308081967 |
| Frozen combined package custody | ACCEPT: exact SHA256 5f833b26ec6c5bd8d661098ec9f4f189e999ee933f49f4fb9e79fb9f0d28b9a8, 33,703,373 bytes; 327 payload hashes, 328 extracted files, 277 original application identities |
| Final combined Windows entrypoints | ACCEPT: actual independent run 46264582234 job 141351579076, 8/8 GUI smokes, original hash and paths verified |
| Physical output, board deadlines, audible CYD | HOLD, no board execution |
| Owner software-only promotion | Explicit exact-head decision required; repository rules and current head/base must be rechecked |
| Release/flash | HOLD |

Prior two QA harness-only failures remain part of history. Frozen START.txt provisional text preserved byte-for-byte; this ledger supersedes only its old software gate status. No later successor or M31 adoption inferred.

M31 #10 exact `6cf297f13ea216cbbc93c0db2958fa6e5406410c`, tree `b25c975b479a698671f0be318846e9f11671fa30`: independent Windows source test coverage 25/25 across runs 46259476029 and 46264323562, not one run. Author 25 target jobs green do not prove independent target rebuild. New QA036 isolated push-only workflow closes remaining Linux GCC/Clang and full 25-profile ESP32 compile/link campaign, three architecture groups, no firmware artifacts. Pending until actual logs and manifests inspected. #15 preserved to avoid old PR-triggered fan-out.

Separately re-executed P27R3 consumer witness archives with GCC and Clang ASan/UBSan from clean spaced-path extraction: XENOBIO 36/36 negative controls and 36/36 guarded BOOT/fresh-contact cases per compiler; Grimoire 48/48 negative and 48/48 guarded cases, 432 neutral callbacks, 48 ordinary-release cases per compiler. Actual source tree blob identities checked at XENOBIO b413a76c, Grimoire 68e0d860 and P27R3 d0592e83. These establish model-side consumer contract requirements only, not physical isolation or a production adapter. Preserve separate physical HOLD.

QA formal receipts #7 comment 7256863654 and #17 comment 7256864010. No merge or firmware distribution.
