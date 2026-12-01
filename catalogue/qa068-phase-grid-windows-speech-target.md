# QA068 — Renaissance phase/grid Windows and speech target custody (2026-12-01)

Claim #7 comment 7316634087. #41 code freeze 8910642fbe42907469be32d302ebf8e15844fee2 / tree e585e42c71091b0d62353d510df1f5322d8ffac5, handoff 8666e662ab52c7d0f01545c3ca2b9baaeab5e313. Existing frozen #17 bf4a9dff / #39 688975be / #40 b9f86bd0 preserved.

## PHASESPACE and CHRONOGRID — independent Windows scoped acceptance

New independent workflow .github/workflows/qa068-phase-grid.yml, QA execution head 852dcb5c1d6a9a34593e9f3fdb6dc08db803f502, run https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46684555372. Both jobs completed success; decoded logs inspected. Exact pinned author artifact/inner ZIPs from QA064, all 74 manifest payloads and 14 native source blobs verified by independent script before building; clean copies checked again. MSVC 19.52.37029.0, CMake Release, MultiThreaded, original and independent rebuilt binaries executed in separate spaced paths with clean Windows PATH. Each of four executables per instrument executed twice (16/16 total); GDI smoke 4/4, desktop lifecycle model 4/4, replay 4/4, Renaissance tests 4/4; no stderr. GDI smoke exercises real paint but not production WinMM; desktop lifecycle tests use modeled device, not physical output. No real endpoint or physical result claimed.

| Instrument | Job | Evidence artifact | SHA256 | Hosted media comparisons |
|---|---:|---:|---|---:|
| PHASESPACE | 142774824749 | 15506127095 | 574313a6d2f186f65e3e1e49d5b26043975d4d4b5eee7b7f418a223a563dec37 | 53 |
| CHRONOGRID | 142774823917 | 15506406948 | 7091e7da36f06a104c0bf90b7e599e7249f0d9e6f298868bd04f5c3fb6b74bcb | 45 |

98/98 hosted comparisons: 23+23+7 phase, 21+21+3 grid. Downloaded both evidence archives and both exact author inputs, verified outer SHA256, ZIP CRC and inner original ZIP CRC; independently compared actual rebuilt standard media bytes against original author media 44/44. Read source.txt, disposition.txt, all stderr empty and actual replay/renaissance/audio-model stdout. PHASESPACE each original/rebuilt 1,303,267 replay checks and 1,404,031 basin checks; 0.001840 attraction / 0.495782 repulsion, 1,382,190 changed samples. CHRONOGRID each 2,891,693 replay checks and 241,215 Renaissance checks, 212,262/230,400 changed samples. Both lifecycle models reproduce held-contact and failed-reset handling.

Disposition: exact changed PHASESPACE and CHRONOGRID native, Windows GDI/clean rebuild/offline audio and package software gates PASS. Prior QA067 author target compile and independent custody PASS; independent target rebuild NOT RUN, real WinMM NOT RUN, physical/release HOLD.

## Speech target custody — actual ELF byte verification

Two downloaded author archives match Actions SHA256 and upload logs, ZIP CRC PASS; actual ELF bytes match embedded SHA256, ELF32 little-endian machine 94 (Xtensa); independently compared .dram0.data + .dram0.bss from linker maps AND ELF sections via readelf -SW, against actual job logs. Author jobs both completed success. Exact source 8910642f and PLATFORM P26 57859079fac8bf8253cca8aaff2a463f6578b2f5 verified in logs and source receipts (first wave event_head_sha; second wave explicit source/tree). No installable BIN present.

| Profile | Run / job / artifact | Static RAM B | Flash B |
|---|---|---:|---:|
| VOCALIS/PHONOGRID frontpanel | 46548676610 / 142306034307 / 15440476713 | 30132 | 378309 |
| TTS003 digital frontpanel | 46548676929 / 142306035431 / 15440397067 | 35228 | 378745 |

Outer SHA256 respectively 86ad77742d9514907cdaf07f475eda9dd9be57231b7a9e0f42a0156602c11559 / cd46446bab35a35d6e243aea1af3d9d2f9de14e5a2e730e36057e8677260a91b. Actual ELF SHA256 respectively 66589f08d3e1896fc6c0e1a0df44743ba84c6ac29c12c339769c4b9994f78154 / fde174d3cfbe01b699cbe2ca15d0b94d3132bb49f67548071484ca541da5aeff. Map/ELF section sizes first 0x4944+0x2c70, second 0x49d4+0x3fc8. Both ESP32 esp32dev 240MHz, espressif32 7.1.3, Arduino 4.20017.260907+dcc1105b, Xtensa 8.4.0+2021r2-patch5, LovyanGFX 1.2.32, XPT2046 d57f64c. No dependency notices in either archive; release rights HOLD. Author target compile/link and independent byte/map/log custody PASS; independent target recompile NOT RUN. No physical audio/timer/display claims. QA066 shared-voice DC finding remains open; no output-quality waiver.

Local reproduction: Python hashlib.sha256, zipfile.ZipFile.testzip(), struct.unpack_from('<H',elf,18), regex top-level map section sizes, subprocess readelf -SW on temporary ELF; compare actual section size, log RAM and flash. For Windows evidence, compare each rebuilt-media member directly to corresponding author inner media member; inspect exact receipts and stderr. No additional predecessor CI.

Next: independent XENOBIO/MEMBRANE/PHOSPHOR changed Windows original/rebuilt qualification; maintain speech DC corrective-owner handoff and no-endpoint distinction; then cumulative #41 disposition. No integration writes, main merge, release, flash, physical or automation change.
