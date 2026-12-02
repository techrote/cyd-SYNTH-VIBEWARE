# P27 cumulative staged actual-TU author receipt — 2026-12-01

Source candidate: `83c6e3d6b2116f3106bcb09c64a82e146e9bf74a`.
Qualification candidate: `f5654c4baf8b74206f9ab1a594be52240b59e959`.
Runner Git blob: `24a8e7db0e614225e3ce90567c267c96d9a645e1`.
Target qualification shell Git blob: `511d7b4276cd1f24eba524b8359bff07c939688f`.

## Actual execution

Local Linux, Python 3.13.5, GCC 14.2.0 (Debian 14.2.0-19), Clang 17.0.0 (10999b6d034fe318f3d56c83bddb6572593a8bb0). Reconstructed the exact staged C++ headers and main translation unit from connector-provided pinned repository bytes, including the exact callback-close transformations and QA054 supervisor. Verified all ten staged input blobs, three mock header blobs and two inherited fixture blobs using the runner's fail-closed Git blob checks. This is the exact C++ staged input reconstruction, not an execution of full SDK preparation. No original runtime source changes.

Commands (with the documented repository layout and exact staged inputs):
```sh
python3 platform/dac-dma-p27/evidence/cumulative-link/run_stage.py STAGE g++
python3 platform/dac-dma-p27/evidence/cumulative-link/run_stage.py STAGE clang++
```

Both commands exited 0. Each compiles two inherited/adapted fixtures with C++17, ESP_PLATFORM-defined mock headers, ASan+UBSan, warnings as errors; executes eight modes in separate processes. Actual output for each compiler:

```text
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

All 12 musical-cycle renders per compiler additionally passed full 240-row staged RGB565 comparison against the pinned Grimoire PanelRaster and adjacent buffer canaries, plus invalid-row rejection; these are assertions within the fixture, not separate log lines. The adapted terminal paths assert request/pending/worker/disabled-retained transitions, late-callback buffer preservation, fault retention, and repeat-stop refusal. Existing cumulative exact SDK-body evidence stays pinned at the earlier source candidate; it was not rerun here.

Shell syntax, invalid-mode refusal, Python syntax and malformed adapter shape/blob negative checks also passed. This supersedes the initial qualification document's staged-native NOT RUN status only.

## Disposition

Author staged native regression PASS; independent reproduction/review PENDING. Mocked DMA/callback scheduling is not the actual ESP-IDF driver, target execution or physical validation. Full SDK prepare/target compile/link, actual resource usage/deadlines and electrical output isolation remain NOT RUN. Local ESP-IDF/Xtensa unavailable; authorized hosted P27 container route is the next step after QA admission of exact batch and runner. No firmware, flash, merge, release, or predecessor ref movement. Preserve HOLD.
