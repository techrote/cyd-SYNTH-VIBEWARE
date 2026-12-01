# XENOBIO — trophic memory [Draft/HOLD]

This successor gives the three populations distinct ecological roles. Orange round grazers consume plants and leave decaying scent. Cyan diamond hunters pursue grazers and transfer energy through bounded bites. Magenta cross-shaped cultivators replenish persistent fertility, favour fertile territory and share energy with co-located grazers. Hunters take longer steps but attack only while hungry, so an encounter is not an unconditional kill. The starting mix favours grazers and cultivators. Each tick rotates its first organism to prevent low slot numbers from permanently monopolising the four-event sound budget. Birth requires both energy and maturity; newborns never take another turn in their birth tick.

Food is the green field, blue records soil fertility, and warm traces record grazer scent. Disturbance removes nutrients and damages fertility after touch ends. Feeding enriches the soil and can seed one cultivator after total extinction. The original FEED / ATTRACT / DISTURB controls and six scenes remain available through the existing single-contact runtime and safety controls.

Sound follows real grazing, hunting, symbiosis, birth and death events. Organism energy and position affect pitch; species affect waveform. Admission remains capped at four new events per 20 Hz tick and eight fixed voices. The integer oscillator and envelope are intentionally simple and are not claimed bandlimited. Events rejected by the sound admission cap still affect ecology.

## First gesture

Select BAL, then FEED and draw a fertile corridor. Cultivators and grazers can inhabit it while hunters follow grazer traces. No pressure or second contact is required.

## Explore

- Feed a corner, release, and inspect persistent fertility and population movement.
- ATTRACT concentrates organisms; bring the distinct shapes together.
- DISTURB carves a nutrient-poor scar. Return to FEED to repair it.
- After extinction, feed an empty location to seed one cultivator without resetting the field.

## Stress and judge later on hardware

Sweep ATTRACT across DENSE while changing to DISTURB, then panic. Judge sound responsiveness, LCD readability of the green/blue/warm field, distinct species and touch effects, and panic/scene recovery. CYD timing, acoustic quality, touch feel and stability are NOT RUN.

## Cloud evidence and resource scope

`replay.cpp` retains six 12-second deterministic actual-core PCM/PPM scenes, block partition comparison, touch/no-touch and interactions-disabled comparisons, lease/panic and 12,000 direct ecological ticks. `renaissance_test.cpp` adds targeted trophic-role, energy-transfer, symbiosis, environmental-memory, extinction recovery, malformed-coordinate, render and bounds checks; it runs six further 12,000-tick stresses. The interactions-disabled comparison suppresses several mechanisms and is not a one-factor ablation.

Native GCC `-std=c++17 -O2 -Wall -Wextra -Werror`: new test PASS, 36,456,302 checks, `sizeof(Engine)=1256`, `sizeof(Runtime)=5248` bytes on the host. Existing replay, 576,000-sample runtime comparison, 100,000 FIFO/publication tests and target-input model also PASS. These are host sizes and modeled behavior, not target heap or physical measurements. New state comprises two 160-byte fields, bounded organism age/feed state, voice species and counters. No allocation, framebuffer, transport or PSRAM requirement was added. Simulation still runs synchronously every 1,200 audio samples; target worst-case deadlines require later qualification.

Build the added test with the instrument CMake project or compile `renaissance_test.cpp` directly. Parent mission preserves donor and cumulative #40. This is original same-repository implementation; no external source or sound assets imported.

## Ecology balance refinement

Visual and population inspection of the first successor revealed that hunters disappeared too early. An overaggressive trial then eliminated grazers in every dense scene and was rejected before publication. The retained bounded model uses longer hunter steps, hunger-gated 12-unit bites, species-dependent metabolism and a 3:2:1 grazer/cultivator/hunter starting mix (truncated for sparse populations). In the retained 12-second scripted runs, dense/balanced/cycle/disturbed finish with grazer/hunter/cultivator counts 12/5/7, 13/2/9, 14/2/8 and 15/3/6. These are exact scenario witnesses, not guarantees of perpetual coexistence. Sparse ends with one cultivator; recovery begins without a hunter. A new targeted test checks that satiated hunters spare prey and that the balanced unperturbed 240-tick scenario retains all three species.
