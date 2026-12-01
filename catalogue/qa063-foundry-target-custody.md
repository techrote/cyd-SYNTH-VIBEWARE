# QA063 — Renaissance foundry target receipt custody (2026-12-01)

Scope: #41 frozen code 8910642fbe42907469be32d302ebf8e15844fee2 / tree e585e42c71091b0d62353d510df1f5322d8ffac5. PR handoff 8666e662ab52c7d0f01545c3ca2b9baaeab5e313. #17/#39/#40 immutable. QA062 native acceptance remains scoped, not overall acceptance.

Independent receipt custody: downloaded both non-firmware archives from author run 46548676632; SHA256 matched Actions metadata and ZIP CRC passed. Both contain exactly ten files, no installable image. Compared 22/22 receipt source-blob entries against the nontruncated remote recursive frozen tree. Actual build.log and size.log show successful link and size for both, and firmware.map present. ELF SHA256 is an author receipt only, not independently recomputed without ELF. Target jobs 142306034821 (MORPHOGEN), 142306035320 (GLYPH) completed success.

| Instrument | Artifact | SHA256 | Static RAM reported | Flash reported |
|---|---|---|---:|---:|
| MORPHOGEN | 15439702436 | 764c699b21a30bfcc4a01d650afd6ef018b08d8093ab25c661f8ea552383a5cd | 45968 / 327680 | 335165 / 3145728 |
| GLYPH | 15440880615 | 996137196ff09a035f0290a88ea78089908336a67f903b85c70f5a58b52d71ca | 35192 / 327680 | 337321 / 3145728 |

PlatformIO 6.1.18; esp32dev, huge_app.csv, espressif32 7.1.3, Arduino 4.20017.260907+sha.dcc1105b, Xtensa 8.4.0+2021r2-patch5, LovyanGFX 1.2.32, XPT2046 0.0.0+sha.d57f64c. Static RAM is not runtime heap/stack headroom. The notice hashes list two LovyanGFX files but no XPT2046 notice; do not infer rights clearance from this receipt. No physical or independent target recompilation claim.

New independent Windows QA063 route uses pinned author artifact IDs and inner digests, exact 35-payload/11-blob checks for each instrument, freshly extracted source rebuild, separate original/rebuilt session and replay, byte-identical media, explicit SDL renderer/audio-callback metrics and post-panic silence. Workflow execution is pending until actual jobs and outputs are inspected. No predecessor reruns or promotion.
