# QA021 — successor closure and TTS exact-source custody (2026-11-28)

## QA020 closed
Independent [run 46194012575](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46194012575), jobs 141131002561 (Windows) and 141131002385 (target), both completed SUCCESS. Reviewed actual logs, not just workflow conclusion. PHOSPHOR 287e1054: 48 manifest entries, six extracted fixture executions, 12/12 media exact; Grimoire 88322674: 37 manifest entries, six extracted fixture executions, 6/6 media exact. Both actual Windows extracted graphical replay paths PASS. Target receipt 15282458495 downloaded and outer SHA-256 81dd9bf9a0485099380527feb11dc4c04ca1b81e1f7792c2b3ac6375ccc25180 verified; 14/14 inner manifest checks; source.txt pins exact source and tree. Independent target build PHOSPHOR 45,376 B RAM / 349,793 B flash; Grimoire 34,416 B RAM / 339,717 B flash. Digital-only, physical BLOCKED. Integration #17 b3d1fd0a223f7aa7168939f660f2f40dd7ba8955 now contains both; nine-profile run 46197702602 was in progress. Prior frozen six unchanged; new integrated eight not yet independently accepted.

## TTS
Frozen #25 source 6a3de390056c85b1fd93b8bdcdbfa1e7a47382cd, tree 5249beada9f6b0f14d86a61f49a465d67cebc87a. Author run [46196156407](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46196156407) native, Windows, target 3/3 SUCCESS. Carrier 84a475484e5b86a080b68dd26b7c5727eb0755ce parents main bf08fb5a38a7fa692026af3bfb08943fb72506ef and exact implementation; tree matches implementation via Git commit API. P17 pin e3152c9127bd0c780f64c244274838fd1d69fec2. Custody only, not independent execution.

| artifact | SHA-256 verified locally |
|---|---|
| 15284555702 native | 8a0afbb5377598f357e838f7bdbdee3f1634b37a9f10c585a9f31e4d9234ff0b |
| 15283983978 Windows | aa2c26d8cdf11be705172d417058267a6ac0aba8efce388a5551c8fefad008e0 |
| 15284715104 target | 2e427060ecce3490a7b0d7b05e120a194a94a94518c07b8895f2ebf1b0588c10 |
| inner Windows ZIP | f02634f703228e914f8c7dc4b650a3169388cf557998335caa6f02f56be5459a |

Extracted into spaced directories; Linux media.sha256 6/6, Windows manifest 16/16 and exact inventory, 3/3 mutated payloads rejected by hash comparison. Independently ran objdump -p on four Windows PE files: replay imports KERNEL32 only; graphical imports KERNEL32, USER32, GDI32, WINMM only. No external MSVC runtime imports. Windows author endpoint receipt explicitly NO_ENDPOINT for both. Not independent GUI or playback execution. TTS target ELF hash matches 66981a08d885f370bfaa8df6afec65b098c95cfd66838e3a9447df785b5356c3; author footprint 30,388 B static RAM, 377,317 B flash; archive contains no BIN. No redistribution of target ELF.

## Cross-compiler media discrepancy (author outputs, independently measured)
Both PPMs byte-identical; all four WAVs have matching format/length and peak 12000, but differ by at most 1 signed PCM16 LSB. Python wave + numpy int32 sample subtraction:

| WAV | samples | differing | max absolute delta |
|---|---:|---:|---:|
| vocalis | 72000 | 108 | 1 |
| phonogrid | 96000 | 209 | 1 |
| vocalis-common-corpus | 856800 | 444 | 1 |
| phonogrid-common-corpus | 856800 | 489 | 1 |

Not byte-identical, no cross-compiler tolerance waiver. New workflow separately compares against each platform's frozen evidence and requires fresh extracted Windows WAV/PPM reproduction in an empty spaced working directory, plus pinned implementation commit/tree, original CTest/sanitizer/probe/target and Windows GDI/endpoint gates. Derived from author workflow with stricter custody gates; no author changes. New target artifact excludes ELF/BIN. Workflow not yet executed at publication. Local git ls-remote failed DNS in this runtime; no fresh TTS C++ native execution claimed.

## Disposition
QA020 independent hosted Windows and target PASS (prior native PASS retained). TTS author CI PASS, archive/manifest/PE checks PASS, cross-platform PCM exact FAIL (difference measured), independent native/Windows/target NOT RUN pending new campaign, real Windows endpoint BLOCKED on hosted runner, physical/merge HOLD. Do not admit TTS yet. Next inspect exact independent run, investigate failures, coordinate integration #17 and speech owner #25; preserve six-instrument owner collection until qualified integrated successor.
