# INTEGRATION-013 — source-only radio coexistence preflight (Draft/HOLD)

Parent frozen #56 a9b38b22286369a9ee96a753890a3cde5787d81d (QA105 scoped cumulative PASS, https://github.com/techrote/cyd-SYNTH-VIBEWARE/pull/56#issuecomment-7365919593). Donor b7c129aeb12f3e834db9856e58ec799833a769a0 (QA104 independent radio session/lease PASS, https://github.com/techrote/cyd-SYNTH-VIBEWARE/issues/2#issuecomment-7364857449). Eight original donor blobs, no donor edits:
- 02acd6ea69418959502c2cf55ca4cafbe71730f0 cluster/spectral/morph/transport/endpoint.hpp
- 36ec29f8dded7cad762386df3c8d01ba9b57c16f cluster/spectral/morph/transport/test.cpp
- 0e13e09358e3358adfb21869609fe939733b3d9c cluster/spectral/morph/transport/README.md
- 3898e85c8013e61080265732cd1b2e211b1cc2d7 cluster/spectral/morph/radio/session.hpp
- c0813ac42b76152e15da28877834f53f4bf667ba cluster/spectral/morph/radio/test.cpp
- 7b47d62dcad61a8654747550a5ce509d7b7b582f cluster/spectral/morph/radio/src/main.cpp
- 77d700b04a8e4e8dd41b9549f950883d62ba6bc4 cluster/spectral/morph/radio/platformio.ini
- 6f403c2f77398782f9e70cfc2009d03544da2caf cluster/spectral/morph/radio/README.md

Inherited morph.hpp aa2146a8fa957133027a9a2de926059153493b94 and pairing.hpp 9847cc3fe2cd4935a96d9af5510752dd5c07169a match donor. Inherited Surface panel ed431bc05b535f3df7eedd3880ce40eee1d07475, performance 633076565af22bc846e332f3ab1fc93008094c13, voice b234f9c34a7946808daecee550bf23fc7fa5b0f3 match local executed subset. New fixture expected blob 6c4be10e311472f09c4d96ddb076f74e18971094.

From repository root:
```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic cluster/spectral/morph/performance/cyd/radio_cumulative.cpp -o radio-cumulative
./radio-cumulative
clang++ -std=c++17 -O1 -g -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-sanitize-recover=all cluster/spectral/morph/performance/cyd/radio_cumulative.cpp -o radio-cumulative-san
./radio-cumulative-san
```
Author executed both on exact six inherited/donor headers and new fixture; each of normal and wrapping clocks: 45,952 exact PCM samples, 14,592,000 exact RGB565 pixels, 15 local surface publications, five oracle-matching radio replies (3 remote / 2 local fallback), final silence, isolated/interleaved exact, no expired surface computation. In-memory delivery and logical time only, no timing inference. The radio endpoint and standalone surface remain separate consumers: this does NOT connect radio transport to the playing surface or activate radio; a shared single-owner scheduler interface requires coordination with HYBRID. No Windows GUI/target rebuild, real radio, physical, mainline, release or flash authorization. QA104 donor target evidence stays donor-specific. Original #56 exact guards retained; no hosted dispatch requested, no new PR until cumulative scope is coordinated. Do not reopen QA105.
