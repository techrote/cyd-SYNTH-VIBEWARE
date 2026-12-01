# QA066 — Renaissance speech independent execution and DC characterization (2026-12-01)

Claim #7 comment 7313198942. Scope #41 frozen implementation 8910642fbe42907469be32d302ebf8e15844fee2 / tree e585e42c71091b0d62353d510df1f5322d8ffac5; handoff 8666e662ab52c7d0f01545c3ca2b9baaeab5e313. P26 pinned 57859079fac8bf8253cca8aaff2a463f6578b2f5 / tree 71f1e34cb55c7607faba25f6f5b4330a84271786. Main bf08fb5a, #17 bf4a9dff, #39 688975be, #40 b9f86bd0 verified unchanged. Direct local clone DNS failure; existing hosted QA route used.

Independent workflow .github/workflows/qa066-speech.yml at 738b21777a4059db74e9a6e8f206baffed07da53. Run https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46660661320. Native job 142688997605 completed success; decoded actual job log inspected. Native artifact 15494501742, server SHA256 d10b9d60db15f1584b4ad18d02889d9bfd56e71d942ca67c5cdeb04b954ec5c6; artifact metadata checked, bytes not independently downloaded in this invocation.

Commands: CMake exact tts-collection source on fresh spaced build paths, GCC 13.3.0 and Clang 18.1.3, -O2 -ffp-contract=off; Clang also -g -fsanitize=address,undefined -fno-sanitize-recover=all. ctest --test-dir <build> -V --output-on-failure. 9/9 each, 18/18 total; 3,096,041 speech Renaissance checks per compiler; Spectral 3248 B / Panel 5532 B native host. Actual looping Spectral post-limiter mean -0.230417, peak 8254, RMS 2234.533569 on both. Native execution PASS. Windows job 142688997303: frozen archive download, exact-source and 38-entry manifest verification, MSVC build and CTest step completed success at inspection; graphical/original/rebuilt replay in progress, no full Windows acceptance yet. No target recompilation or physical execution.

## New cross-specimen DC evidence

Fresh 13 WAVs per compiler, 24 kHz mono int16; all 13 numerical statistic rows identical GCC and Clang (not claimed byte parity). Full clip and final one-second means, PCM counts:
| Specimen | Full mean | Tail mean |
|---|---:|---:|
| vocalis.wav | -258.953 | -295.070 |
| phonogrid.wav | -226.455 | -284.661 |
| xenolalia.wav | -248.542 | -257.736 |
| xenolalia-isolated.wav | -291.222 | -289.582 |
| vocalis-complete-paged.wav | -135.623 | -246.032 |
| phonogrid-complete-paged.wav | -166.309 | -300.275 |
| spectral-complete-paged.wav | -0.450 | -10.883 |
| spectral-free.wav | +0.400 | +7.902 |

All five spectral full-clip means within +/-0.451; eight other clips negative means -123.172 to -291.222; those eight reach +/-12000 peak magnitude (engine limiter ceiling, not int16 rail). Sustained negative tail in three instrument examples corroborates integration #7 observation, not merely onset/ending bias. Source inspection: shared Voice in instruments/tts-articulation/common/speech.hpp lines 442-447 uses input high-pass then clamps without post-limiter mean correction; VOCALIS, PHONOGRID and XENOLALIA consume shared voice. Spectral separate path in instruments/tts-articulation-003/core.hpp lines 195-201 subtracts post-limiter running mean with half-gain headroom. Plausible limiter-induced offset mechanism; no pre/post instrumentation proving causality yet. Existing Spectral correction gate passes. Separate shared-voice output-quality finding; do not silently extend Spectral threshold to other engines or automatically invalidate predecessor acceptance. Request speech owner evaluate causal pre/post limiter statistics, characterize settled and transition cases, propose scoped successor with headroom/level, timing, panic, partition and exact-media regressions if warranted. No source edit by QA, no physical hazard/audition claim.

Remaining: finish independent Windows job disposition, changed instrument Windows/target gates, cumulative #41 review. No mainline merge, release, firmware publication, or automation change.