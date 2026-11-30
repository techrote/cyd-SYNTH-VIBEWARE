# M6 preflight — native reference contrast (2026-11-28)

PORT #13 / #23, Draft/HOLD. M5R3 exact `88322674c1bef2692162d9f48402c6171a0c2c94` author [run 46191536781](https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46191536781) Linux, Windows and digital-only ESP32 target all PASS. Preserve those exact qualified pins; new comparison tool does not change the engine, adapter or workflow.

Reference: FM-1-VIBEWARE #10 exact `a08c66afd7471f0c320d415cde730a0abf422c36`, author [native run 46191928057](https://github.com/techrote/FM-1-VIBEWARE/actions/runs/46191928057) success. Read-only local comparison of the two original engines; no upstream source, object, audio or table is imported or redistributed here. Reference rights remain uncleared for reuse. This is not a claim of sonic parity or independent listening.

## Exact inputs and reproduction

From this instrument directory, provide a separate locally accessible exact pinned reference checkout as REF, set to its instruments/grimoire directory. Check raw Git identities (no filters) before compiling:

- CYD core.hpp: 32257b4dd0ca79d2f365c4c6990fd584c7a71a66
- REF/orbit.c: 191827b6b08ef718758e84ffd4c35b492cbdc5a3
- REF/orbit.h: 9cd23e73a6bd6903c2c712fef86110875c148de4
- compare_reference.cpp: ef22b7d5a104b76441fdcab2096cfe819b1b65ed

```sh
git hash-object --no-filters core.hpp "$REF/orbit.c" "$REF/orbit.h" compare_reference.cpp
gcc -std=c11 -O2 -Wall -Wextra -Werror -c "$REF/orbit.c" -o ref-gcc.o
g++ -std=c++17 -O2 -Wall -Wextra -Werror -I "$REF" compare_reference.cpp ref-gcc.o -o compare-gcc
./compare-gcc > gcc.csv
FLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all"
clang -std=c11 $FLAGS -Wall -Wextra -Werror -c "$REF/orbit.c" -o ref-clang.o
clang++ -std=c++17 $FLAGS -Wall -Wextra -Werror -I "$REF" compare_reference.cpp ref-clang.o -o compare-clang
./compare-clang > clang.csv
cmp gcc.csv clang.csv
sha256sum gcc.csv
```

Actual local executions GCC release and Clang ASan/UBSan PASS. 3 materials x 128 X coordinates x 2 Y endpoints = 768 matched scenarios, each core renders 4096 held PCM samples per scenario (3,145,728 each), followed by measured release, rearm and 128 panic samples. 384 Y-causality comparisons per engine; 24 distinct monotone carrier increments per material in both, Y changes PCM without changing settled carrier pitch. All 768 cross-engine PCM hashes differ. Exact same 768-row CSV under both compiler configurations, SHA256 4c7254ec30d01c976128e5f6bc145156a0aaa07b866576ef5ee5afc7ea8ef773. No runtime allocations or instrument changes introduced by this offline harness. The comparator itself intentionally uses host-only storage.

## Musical differences measured

Carrier pitch from observed phase increment, not spectral fundamental or listening. CYD: 110.000–415.305 Hz (A2–G#4); FM-1: 65.406–246.939 Hz (approximately C2–B3). Endpoint offset approximately nine semitones, and raw X quantizer boundaries differ. Both are 24 kHz and chromatic; do not label them pitch-equivalent. Envelope duration is number of samples from full envelope to exact zero. Peak and RMS are digital sample units across all held blocks, not analogue loudness.

| Material | CYD release samples | FM-1 release samples | CYD peak/RMS | FM-1 peak/RMS |
|---|---:|---:|---:|---:|
| Amber | 1366 | 1725 | 7717 / 3198.18 | 28000 / 7274.25 |
| Iron | 1366 | 745 | 7448 / 3114.36 | 28000 / 13442.69 |
| Abyss | 1366 | 2979 | 7150 / 3073.96 | 25934 / 10521.68 |

CYD is a touch-native interpretation with more digital headroom and common 56.92 ms envelope release, rather than the reference's material-dependent 31.04–124.13 ms release. A future explicit reference-register option and differentiated envelope could improve musical compatibility without silently replacing existing authored presets; not implemented or approved by this comparison. Preserve M5R3 musical defaults and predecessor media.

## Next gate

PLATFORM P17 explicit interrupt ownership pending target/transitive IRQ qualification. Do not enable DAC or distribute firmware. M6 actual shared driver integration remains blocked on those gates. The next distinct upstream family CHIMERAVOX #38 has an issue but no qualified implementation as inspected; CYD speech branch #25 already owns VOCALIS/PHONOGRID, so no overlapping port starts. M5R3 Windows audition stays available; coordinate exact successor qualification with QA/integration. No extra CI job, physical execution or merge. New comparison tool local author evidence only.
