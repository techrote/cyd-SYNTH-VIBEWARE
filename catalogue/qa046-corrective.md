# QA046 — scoped desktop corrective admissions (29 November 2026)

Frozen cumulative #17 a946043ea23058d2b0e76a101eb8d4432662b6d7. Historical QA042 private audition evidence retained, not unrestricted interactive audio promotion. No main/physical/release admission.

| Corrective PR | Exact source | Independent Windows | Scope / remaining package gate |
|---|---|---|---|
| #11 PHASESPACE | 256b3b149140935cd0e3e56d73a45bb975abbfbc | PASS QA045 | Graphical/PCM and clean checkout MSVC 3/3; standalone sources/tree/manifest omitted; extracted source BLOCKED |
| #18 CHRONOGRID | 7310e48a52016a761d40782eddc01da3f97ad2db | PASS QA045 | Graphical/PCM and clean checkout MSVC 3/3; standalone source omitted; extracted source BLOCKED |
| #35 Xenoresonator | 4f01bf0c078c0471d3ed49b472b9ef68729ea4fb | PASS QA045 | Actual-core modeled regression and extracted graphical/PCM; embedded commit/tree omitted |
| #37 Chronomorph | c4237488f6c1dcc99914e8bbf327b7079053ff0b | PASS QA045 | Actual-core modeled regression and extracted graphical/PCM; normalized native sources/manifest PASS |
| #20 XENOBIO | d60ba81eaa7a9f0d59383bb108784d7d534ce41a | PASS QA043 | Previously admitted, scope retained |
| #38 Ecophon | db73c712e2d7e09ef6d833a889c39162058647f5 | PASS QA046 | Graphical/PCM, recovery and 18/18 actual-core modeled cases; 28/28 manifest, 7/7 normalized Git blobs, ten exact media |

All six scoped desktop corrective inputs ADMITTED for integration only, not acceptance of a combined successor. Use exact minimal source overlays, retain existing hardened cumulative package workflows, and independently qualify final integrated successor. No package-gate waiver. Actual endpoint fault injection NOT RUN, physical HOLD for all, owner audition NOT RUN on successor. Retain prior target evidence only with exact source-input equivalence; new successor target disposition required.

- QA045 actual job 141526835257, run 46320369013, disposition artifact 15334040526 downloaded SHA256 791bd2829c2f9fa35611993b48195a10378deef39bcaa9b2ee3024416f0ffd6d. Four results verified against actual logs.
- QA046 harness 58d36ac0ad203c51e2a1af16c29c830ca66538e8, tree bcf7ff8871aa65645090256540fbf0f4299d1b4b. Actual Windows job 141544435338 run 46325883286 SUCCESS, artifact 15335957122 downloaded digest e73f9e4eac0cb9e8c610ea499416279becd1af5e5c9a0044b2952b466c29cbbf matches upload and metadata. Actual Ecophon 2,304,000 partition samples; 576,000 matched PCM; 7,680,000 matched pixels; 200,000 FIFO; 68 timer stages; 48 silent blocks; graphical played/changed/stopped/restarted=1, frames=69, violation=0. Author archive 15334377062 outer SHA256 9a21d05d51eb77c6f760a5c5f2b548708d75b019048b6ea13d9cdad17dec4392, inner d5f42e97362127bd57967c09408f6ca0c991fb2de56f6c49057c187b55c07322; source tree 3c5cee153e090ca5d335580f414c0e15ab67d2bb.
- Independent Ecophon actual generate()/audio() + real Runtime, GCC/Clang ASan/UBSan nine cases each; successful panic three silent subsequent writes, refused reset zero further writes, retained PCM hashes and no reentry. Source-only witness SHA256 c8cd57ea146e2a4e23cb52d856eb90adc0a3bf1f17bee4d9cc68c3b4a977014a. Modeled driver only.
- QA workflow isolation: eight historical pull_request workflows now opened/reopened only on this QA branch; original immutable execution refs retained. New QA046 is exact QA-branch push + path filtered. Actual run listing at QA046 head showed one fresh run, no historical fan-out. Do not treat archived/skipped checks as new passes.

## HYBRID follow-on, not cumulative admission
R1R4 source 92ced2861f1238770a8548a972fd31e9069221f7 tree a5ab6bfc8857c9c7f617bc2ca529ddf3eeb2b7bc, author harness 483be54846c497bc4b6bd29461965e3ae392adf8. Actual author job 141525119861 SUCCESS. Independently recovered artifact 15333686574, outer 7a88176982cdd5894d54ef62feee86efbd65e4016caf63f24dd1a7af3e05af24, inner 290363d20b2643c7a2377c50bbf7ac6fc561457848aadce2623289005eb4346a, both CRCs PASS, 58/58 complete manifest, 23/23 x64 PE, 4/4 receipts (source-pr-head.txt intentionally pins corrective source per author workflow). Independent R4 Windows replay and exit contract NOT RUN. R1R3 scoped historical admission preserved; no endpoint or physical wireless claims.

Next: INTEGRATION assemble one minimal cumulative six-correction successor, full author delivery then independent exact-head qualification; QA separately exercise R1R4 extracted process exit statuses and GUI/audio replay. Physical DAC/DMA remains PLATFORM-owned HOLD. No merges/releases/flashing.
