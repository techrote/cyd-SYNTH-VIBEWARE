# TTS four-instrument collection — Draft/HOLD

Exact donor #25 6a3de390056c85b1fd93b8bdcdbfa1e7a47382cd; donor #34 e675643ac65d8bb2c0e58b8359cec57c3211c3eb (host checkout 00ce50bcca3483afe2fde4be72a192ad0c9f4b46, no file changes on comparison, tree bd79a8cb0e04a296c784a58e053d5d6de7d16f1c). P26 57859079fac8bf8253cca8aaff2a463f6578b2f5 digital-only. P27 #33 external isolation and physical qualification HOLD. No flash/release/merge or optional cluster.

## Start

Extract entire Windows archive to a folder with spaces. Run one of the four EXEs at a time. Close the current app before switching. Launch normally for actual waveOut; --smoke is graphical/no-device core replay; --waveout-smoke is production submission/observed completion probe. Exit 77 means waveOutGetNumDevs()==0; open, prepare, reset, write or cleanup failure is not NO_ENDPOINT. Submitted and observed nonzero completions are not audible/intelligibility proof. Failure during cleanup retains process-lifetime PCM/header memory; no retry/reentry. OS call completion time and real fault injection remain unqualified. Second-wave apps share the existing optional F2 panel switch but each launches its own default identity.

| Instrument | Main controls | Audition |
|---|---|---|
| VOCALIS | central mouth field, left pitch/right effort, two phone rows; bottom phrase/record/replay/noise/panic; Space phrase, type text, Esc panic | manual glides, consonants, replace phrase, record/replay, focus loss |
| PHONOGRID | 16-cell pages, five phone banks, pitch/stress/duration/transition; lower Play restart, lower Loop page, lower Layer bank; Enter import, Space play/pause, F5 restart, Page Down page, Esc panic | paint and mutate, import long phrase, pause/resume (producer position, not audible exact), restart |
| XENOLALIA | tap agent, paint walls, erase, pressure, motif injections; AUTO/SOLO/panic, F2 optional switch | seed ecology, wall isolation, single voice, panic |
| SPECTRAL MOUTH | F1/F2/F3 band buttons, spectral field, pitch/voice/time lanes, scrub, ERAS/UNDO/REC/RPLY/MODE; PLAY/PAUS/LOOP, type ASCII, Esc | edit trajectory, record/replay, undo, change mode and panic |

Original fixed-window WAVs and rendering PPMs remain in the collection. New complete-paged WAVs are offline actual-core renders using a bounded word-boundary plan (512 input bytes, max 16 pages of 48 tokens; fresh engine and 70 ms pause per page). All words in the supported 17-item corpus are conserved and every page admitted without parser/grid/spectral truncation; final silence/completion checks and TSV sample counts required. This changes phrasing at page boundaries and does not establish natural intelligibility or continuous live long-form speech. XENOLALIA is a symbolic ecology and text corpus is N/A. Legacy 13 valid/4 truncated receipts retained. Capture and producer clocks are not device acknowledgements.

Digital target: two existing front-panel builds (four instruments, one owner per profile). First wave now routes the interactive block path through the same pinned ClockSink used by the second wave. Both compile/link against P26; no combined four-engine target binary, physical DAC/DMA/I2S activation or installable BIN. The display/touch backend remains the existing digital engineering profile. Boot probe failure, starvation or strip failure stop the profile. Actual target performance, touch/analogue coexistence, timing, heap, stack and electrical isolation require authorized physical test.

Build from repo root with exact P26 checkout at platform-pin:
```
cmake -S instruments/tts-collection -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```
On Windows use -A x64 -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded and --config Release / ctest -C Release. The collection workflow packages and exercises all four EXEs; separate inherited workflows are not independent review. No live device test from hosted no-endpoint. QA #7 to reproduce exact package, actual production-function WinMM fault paths and physical hold independently.
