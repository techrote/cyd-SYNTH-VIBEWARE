# QA079 — P27 staged-TU admission and #46 corrective closure — 2026-12-02

Claim #7 7333297999. Exact P27 runtime 83c6e3d6b2116f3106bcb09c64a82e146e9bf74a; qualification 999f96cd37e639406f7ac14301c0cc48ce37bf32. Live compare: 2 commits, exactly four added evidence/runner files under platform/dac-dma-p27/evidence/cumulative-link; no runtime delta. #33 b56e6b320e34bfed6df4917c14b197fa6b8ba013 and #17 bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774 observed Draft/HOLD unchanged.

## Independent staged-TU execution and compile-only admission

Independently reconstructed actual staged main and original Session/bridge from exact connector bytes; original Git hashes ac9334f9b10a51551d36b08d6a87befccf12a6c3 and b27d7847c7375c0bac497f9343dd79da6e15ce96. Applied the five exact unique replacement operations of callback-close transform, output hashes fa1390dfa5193eba576d7c285acc27d25d129b6a and 2f805df8281f6a43ae8886017a7c2019b4c3baf3. Retrieved QA054 supervisor from pinned 2a6126b1b387f8093444b0a86b42d02e61d9e3fd. Four actual Grimoire consumer headers recovered from downloaded Windows artifact 15341589622 (outer SHA256 fd1323f1e37ac02a229964e5796795e24d7e659659aaa71796e94c76717a43e0; inner a3984fe9644f68c6c768d1c8da639bc51d0d1cad857e97f9fe5e39270fe2e2e3 matched included digest, CRC pass), all four exact consumer Git blobs match 68e0d8606dd20099e1e4d3fef950182ae60f1b9d pins. No claim of new Windows execution of that older artifact. Inherited tests and three mock headers recovered and Git hashes verified. Actual executed run_stage.py hash 24a8e7db0e614225e3ce90567c267c96d9a645e1, unmodified. All ten staged, three mock and two fixture Git blob guards passed. Reconstructed staging directory contains spaces.

Commands:
```sh
python3 platform/dac-dma-p27/evidence/cumulative-link/run_stage.py "STAGE SPACE" g++
python3 platform/dac-dma-p27/evidence/cumulative-link/run_stage.py "STAGE SPACE" clang++
```
Actual Python 3.13.5, GCC 14.2.0, Clang 17.0.0; ASan/UBSan, -Werror, ESP_PLATFORM mock headers; both commands exit 0, eight process modes each, no sanitizer report. Output:
```
PASS 6 real musical flush commands, full neutral drains, stale/held rejection, fresh PCM and terminal held-pad panic
PASS inert app_main; 12 real staging-core/model DMA drain/rearm cycles; pre-ready/invalid/other/held/stale/denied rejected; 36 delayed/old capture cases refused, fresh EOF lease and terminal fault
PASS terminal denied; no rearm
PASS terminal denied-mute; no rearm
PASS terminal invalid; no rearm
PASS terminal panic; no rearm
PASS running acquisition loss cancels real contact, drains neutral, rejects old/held intent, fresh PCM restored
PASS queued acquisition loss cancels real contact, drains neutral, rejects old/held intent, fresh PCM restored
PASS acquisition loss isolation refusal terminal
```
Both runs exercised full 240-row RGB565 staging/PanelRaster equality and canaries on 12 cycles; late callbacks leave buffers unchanged after terminal stop, repeated request/stop denied. GCC log SHA256 4a949190d0ad536d9e2dd45f0e5f33039c05c7f2f520b35f172848a14c4848e4; Clang d98a67eeae3526c0f471669657cf7457da7098b06ac08517777c34e97800e09f (compiler-name lines differ). Real core PCM and RGB565, mocked SDK, not hardware.

Reviewed exact qualify_target.sh blob 511d7b4276cd1f24eba524b8359bff07c939688f and prepare.py source: fresh separate work, exact SDK/consumer and source/output blob pins, full stage preparation prior to mutation, staged-native witness, original assertion gate and IRAM static screen, inert app_main and receipts-only publication. **ADMITTED for the one existing authorized isolated compile/link-only qualification campaign** at exact 999f96cd, runtime 83c6e3d6, exact runner and shell blobs; PLATFORM owns execution. Explicitly pin checkout/tree, disposable ESP-IDF v5.4.2 f5c3654a1c2d2a01f7f67def7a0dc48e691f63c0 and consumer/QA054 above. Execute full preparation and required native body regressions; preserve Clang absence as NOT RUN if applicable, do not waive any gate; publish nonfirmware receipts only. No local SDK preparation, full SDK-body rerun, target link, actual cache closure, runtime deadlines, target execution, electrical isolation or board readiness claimed here. All remain HOLD where applicable. Admission is to attempt the test, not to use firmware or activate hardware. No new dispatch by QA.

## #46 corrected diagnostic gate closed

Corrected head 90325a556d13f69c888273119e6174400b324bd0 / tree 782eb671dbec45409b1e634d9211a483b2d481e1. Compared to QA078 8ef7be72ff74c8522f2fe902fbc4225744bd1e38: exactly two workflow ancestry-guard changes and one literal in cluster/multi_tx_diag_test.py; no runtime or build config change. Six pins retained, --sanitize now explicit, original ancestry checks preserved. Native run https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46796116475 actual four jobs SUCCESS; sanitizer job 143170514209 logs verify exact checkout, reconnect 160 cycles and 534 diagnostic checks/12 mock cases PASS. Target run https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46796116486 actual 12 jobs SUCCESS. QA078 prior 12 maps independently inspected; no redundant fresh target archive audit or independent recompilation claimed.

Actual corrected Windows artifact 15563712589 downloaded. Outer SHA256 d14d281f35ae018e7317d8c1b1985f7c7d71637cb1f070eec6170067c94afbfc matches live metadata; inner 0abd97d918345a412034a863c7b4cb3ec0b13f5914284ba898addc88201a13d6 matches included digest; CRC, 62/62 manifest coverage/hash checks (normalize Windows path separator only), 23 x64 PE32+ headers PASS. Actual source-commit and PR-head receipts both exact corrected head; reconstructed nested source Git cluster tree cf81855e01abf6cd76e427e9cca315abf4b4090e matches package receipt. Actual diagnostic script blob 54fd2b889f6064c9f9bf77b4be0cd772cf9b42f9. Run from extracted source, unmodified:
```sh
python3 cluster/multi_tx_diag_test.py --sanitize --cxx g++
python3 cluster/multi_tx_diag_test.py --sanitize --cxx clang++
```
Both actual exits 0, 534 checks/12 mock cases, identical log SHA256 0bccec0b6007203ec3311439dd81ce4fa449227d3b64f98e4df75a69dbbe378e. Hosted extracted Windows rebuild receipt exact corrected head, 100 raw blobs and 3 selected CTests PASS; not independent Windows re-execution. **Scoped combined HYBRID software acceptance** at exact corrected head: prior independent runtime evidence preserved; obsolete-pin HOLD closed, corrected independent diagnostic + package custody PASS. No unrestricted cumulative sixteen-instrument package acceptance, merge, release or physical authorization. Private wrapper original-byte transfer unchanged; speech corrective admission outstanding. Next consume PLATFORM actual inert compile receipts and HYBRID080 #47 completed scoped evidence (no donor admission yet); speech correction remains separate. No automation changes.
