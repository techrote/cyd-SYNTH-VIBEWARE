# QA067 — Renaissance speech Windows disposition and changed target custody (2026-12-01)

Claim #7 comment 7314896506. Exact #41 implementation 8910642fbe42907469be32d302ebf8e15844fee2 / tree e585e42c71091b0d62353d510df1f5322d8ffac5; handoff 8666e662ab52c7d0f01545c3ca2b9baaeab5e313. P26 57859079fac8bf8253cca8aaff2a463f6578b2f5 / tree 71f1e34cb55c7607faba25f6f5b4330a84271786. #17 bf4a9dff, #39 688975be, #40 b9f86bd0 unchanged on intake. No reruns.

## Speech independent Windows gate

QA066 independent run https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46660661320, job 142688997303 completed success, all steps PASS. Actual decoded logs inspected; downloaded evidence artifact 15493958937, SHA256 f2b7d1f0e970615c11c166763716d009a6960b526e24a1aaf70eb5676a972e2e matches upload log and API metadata, ZIP CRC PASS, 34 entries. source.txt independently matches all four source/tree pins above. MSVC clean exact-source build in spaced path, CTest 9/9, 3,096,041 Renaissance checks, cleanup callback model 124 cases (not actual WinMM fault injection). Original and rebuilt VOCALIS, PHONOGRID, XENOLALIA, SPECTRAL MOUTH GDI smoke 8/8 PASS. Evidence media-parity.txt records 18/18 exact author-media files per original/rebuilt run (36 comparisons); bytes of media not in this small evidence archive. Every production waveOut probe NO_ENDPOINT with zero submitted/nonzero/completed_nonzero/reset counts; all stderr empty. Scope: independent Windows clean-source build, graphical and deterministic offline replay PASS; production endpoint submission/completion BLOCKED; actual audible/physical audition NOT RUN. Shared voice DC finding QA066 remains open with #36; no full output-quality acceptance. SPECTRAL MOUTH correction independently reproduced. Do not conflate successful no-endpoint handling with real playback.

## Five changed target archives

All five author target jobs completed success; actual decoded job logs and downloaded archives inspected independently. SHA256 of each complete ZIP matches API and upload log; CRC PASS, exact source commit and tree in each archive match freeze. Linker maps read independently; .dram0.data + .dram0.bss reconciles the reported static RAM for all five; no installable BIN or ELF in these archives. ELF hash receipts cannot establish ELF byte custody.

| Instrument | Run / job / artifact | Static RAM B | Flash B | ESP32 platform |
|---|---|---:|---:|---|
| PHASESPACE | 46548676697 / 142306034905 / 15441195903 | 27632 | 379213 | 6.10.0 |
| CHRONOGRID | 46548676634 / 142306034717 / 15440701814 | 25440 | 374829 | 6.10.0 |
| XENOBIO | 46548676845 / 142306035151 / 15439818159 | 33608 | 376613 | 6.10.0 |
| MEMBRANE | 46548676626 / 142306035005 / 15439882383 | 28812 | 347689 | 7.1.3 |
| PHOSPHOR | 46548676598 / 142306034496 / 15440461368 | 54432 | 360533 | 7.1.3 |

Outer SHA256 pins in row order:
- 539b3ed7d206c800443278d448fb7c4dd21a0055982f6e3f1e0e1e05d13532f0
- 990bc41ee9b7c3cf715deee824760ce79905703d8751213dfa09fc300a16d8e4
- 178eb916fa70a3e2ec411826af382ab285cf99d405d9b83c6a59376abedc2fe4
- ac4014ceee0aa809416898f3856b59dd51c5dcd881d2de90abfa56f60dcdb5ad
- f20e44cb20b48a6d77dcd6d3dc53f1cde32ee41255dd42afa9455cd84831c779

Inner manifest rows PHASESPACE 5/5, CHRONOGRID 6/6, XENOBIO 6/6; MEMBRANE/PHOSPHOR no full inner SHA manifest, outer byte custody PASS, map/source/config and toolchain receipts inspected. Board esp32dev, 240 MHz, 327680 B static RAM reporting denominator, 3145728 B application partition. Xtensa 8.4.0+2021r2-patch5, LovyanGFX 1.2.32, XPT2046 d57f64c (v1.4); Arduino framework 3.20017.241212 or 4.20017.260907 both dcc1105b. MEMBRANE/PHOSPHOR notice-hashes enumerate only LovyanGFX and GFXFF, not explicit XPT2046 notice; first three archives lack notice receipts. Release rights HOLD; no inference of license violation. Author target compile/link PASS; independent archive/source/size/map reconciliation PASS; independent target compilation NOT RUN; runtime heap, stack, audio timing, physical NOT RUN. Different platform versions are recorded, not normalized or silently upgraded.

Local commands: Python zipfile.ZipFile.testzip(), hashlib.sha256(archive bytes), parse SHA256SUMS(.txt) with split(maxsplit=1) and hash exact member bytes; parse top-level .dram0.data and .dram0.bss sizes as hex, compare sum with actual job log size output; read source/tree, toolchain, graphical and media parity records directly. No source modifications or CI dispatch.

Next: independent Windows graphical and clean extracted replay for PHASESPACE/CHRONOGRID/XENOBIO/MEMBRANE/PHOSPHOR; speech target custody; carry shared-voice correction on separate owner-authored successor only, confirm actual endpoint on owner machine. #41 cumulative Draft/HOLD remains. No mainline, release, hardware or automation change.
