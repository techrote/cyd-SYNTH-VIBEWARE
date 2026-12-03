# INTEGRATION-009 — source-only cumulative preflight (Draft/HOLD)

Parent: frozen QA088 #55 `60d7bc7f9e211d0fd71ea4fa27270d6bf78d4a03`.
Donor: QA096 scoped native Surface `4be1d2b87e94791e7a6b73ed8f68cb5a3e67a8d8`, [independent disposition](https://github.com/techrote/cyd-SYNTH-VIBEWARE/issues/9#issuecomment-7353785386).
Original donor's source/provenance: [HYBRID086](https://github.com/techrote/cyd-SYNTH-VIBEWARE/blob/4be1d2b87e94791e7a6b73ed8f68cb5a3e67a8d8/cluster/spectral/morph/README.md). Selective exact same-repository blob adoption for preflight only; no external source or binaries.

Eight exact donor paths (all added, no existing source edited):

- `cluster/spectral/morph/morph.hpp` — `aa2146a8fa957133027a9a2de926059153493b94`
- `cluster/spectral/morph/voice/voice.hpp` — `b234f9c34a7946808daecee550bf23fc7fa5b0f3`
- `cluster/spectral/morph/performance/performance.hpp` — `633076565af22bc846e332f3ab1fc93008094c13`
- `cluster/spectral/morph/performance/cyd/panel.hpp` — `ed431bc05b535f3df7eedd3880ce40eee1d07475`
- `cluster/spectral/morph/performance/cyd/test.cpp` — `5be0170cd0512132a876d90ea3c1a6393ed5fa4d`
- `cluster/spectral/morph/performance/cyd/target/src/main.cpp` — `21c0d801f16eec74ca667c5c58a778fcbb0d7061`
- `cluster/spectral/morph/performance/cyd/target/platformio.ini` — `39987fe9e41f1e27d9ac14dcc9522d2903cd0654`
- `cluster/spectral/morph/performance/cyd/README.md` — `1b409a159acd3d23fd13a76b9e0c4e6e327d971b`

Two new integration-authored build/test paths and this note. No root cluster CMake changes, no CI changes, no radio or desktop GUI donor, no cooperative scheduler activation. Existing exact-head guards deliberately remain unchanged. Do not open a PR or dispatch inherited workflows from this staging branch until a finite production candidate has reconciled guards and admission with PLATFORM/QA. This is not a promotion candidate.

From repository root:

    cmake -S cluster/spectral/morph/performance/cyd -B "build spectral preflight" -DCMAKE_BUILD_TYPE=Release
    cmake --build "build spectral preflight" --config Release
    ctest --test-dir "build spectral preflight" -C Release --output-on-failure

Author execution from actual #55 extracted source and four exact hash-verified donor headers: GCC 14.2 Release and Clang 17 RelWithDebInfo ASan/UBSan PASS. Each run checks isolated versus interleaved PCM and complete captured pixel arrays, checkpoint immediate loss/catch-up/rejoin, spectral release during outage and fresh rearm; 192000 samples per instrument, 153600 ReactionField projected pixels, 15360000 Surface RGB565 pixels, 44 spectral publications, no expiries. Explicit checks remain active in Release. Model clocks and in-process packet delivery only; no actual sockets, peripheral/scheduler binding, timing or physical claim. New test blob expected `ac1d49dd66caefcddac0b39fc02c215707d4bf8a`, CMake blob expected `4ac1e84c17d442a0a65791bef83cdfdb9b0f949a`. Independent cumulative review pending.

HYBRID097 Windows GUI remains FAIL: job 143699697693 passed compile and ZIP checksums, failed first press/move smoke; HYBRID corrective owner. QA089 cumulative scheduler/radio admission and PLATFORM timing/cache safety remain separate. No merge, release, firmware output, or physical authorization.
