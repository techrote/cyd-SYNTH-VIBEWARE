# CYD SYNTH VIBEWARE

**An experimental touchscreen audiovisual instrument and firmware laboratory for the ESP32-2432S028R Cheap Yellow Display (CYD).**

Sister project to [FM-1-VIBEWARE](https://github.com/techrote/FM-1-VIBEWARE). Develop original, playable instruments, spatial composition systems, artificial acoustic ecologies, procedural visual synthesizers, and distributed performance tools. Treat graphics and touch as first-class parts of an instrument, not decoration on a conventional synth. Visual-only instruments are legitimate.

## Start here

- [Programme and implementation issues](https://github.com/techrote/cyd-SYNTH-VIBEWARE/issues)
- [Engineering worker protocol](AGENTS.md)
- [Architecture](docs/ARCHITECTURE.md) and [hardware contracts](docs/HARDWARE.md)
- [Diviner performance characterisation](docs/PERFORMANCE.md) and [wireless compute clusters](docs/CLUSTER.md)
- [Instrument catalogue](docs/CATALOGUE.md) and [development roadmap](docs/ROADMAP.md)
- [Worker roster](docs/WORKERS.md) and [schedule-ready mandates](docs/SCHEDULES.md)
- [Qualification and owner delivery](docs/QUALIFICATION.md)

## Instrument Renaissance successor

This branch contains the **INSTRUMENT-RENAISSANCE-001** successor to the ten-instrument MEMBRANE cumulative candidate. It preserves the earlier cumulative histories, adds the four speech instruments, advances six existing instruments, and implements **MORPHOGEN** and **GLYPH**. The resulting population is sixteen separate instrument cores/apps; it is not one combined firmware image or a new launcher.

Start with the [Renaissance audition guide](docs/INSTRUMENT-RENAISSANCE-001.md) for gestures, behavioural changes, resource bounds, exact-source evidence and remaining HOLDs. [Draft PR #41](https://github.com/techrote/cyd-SYNTH-VIBEWARE/pull/41) carries the current qualification and package links.

| Advanced instrument | What the surface now does |
|---|---|
| PHASESPACE | Attracts or repels oscillator phases through a persistent phase-memory basin. |
| CHRONOGRID | Paints local half-speed/double-speed time into running clocks. |
| XENOBIO | Feeds, attracts and disturbs a trophic ecology with soil and scent memory. |
| PHOSPHOR | Draws optical cavities whose boundaries and delayed feedback shape sound. |
| MEMBRANE | Stretches an anisotropic modal surface and places persistent damping pins. |
| SPECTRAL MOUTH | Plays smoothed spectral trajectories on a fixed sample clock, with bounded post-limiter DC correction. |
| MORPHOGEN — new | Seeds a chemical sheet and moves pickups onto evolving fronts. |
| GLYPH — new | Draws executable paths; cursors, corners and encounters generate sound. |

All work remains **Draft/HOLD**. Native replay, sanitizers, Windows evaluators and target compilation are cloud evidence. Physical audio, touch, LCD quality, timing and stability have not been assessed. The two new target adapters are digital PCM/hash profiles without DAC/I2S audio output; use their native evaluators for audition. No flashing or mainline merge is authorized by this branch.

## Founding instruments

| Instrument | Design direction |
|---|---|
| PHASESPACE | Coupled oscillators and phase geometry: touch the actual sound-generating dynamics. |
| CHRONOGRID | Spatial, interacting clocks, polyrhythms and touch-painted events. |
| XENOBIO | Bounded artificial-life simulation with causal acoustic ecology. |
| PHOSPHOR | Recursive visual feedback, expressive fullscreen gestures and optional sonification. |

The [current catalogue](docs/CATALOGUE.md) distinguishes implemented instruments from the remaining concept pool. VECTORFIELD, MEMBRANE, MORPHOGEN and GLYPH now have implementations on this successor.

## Reference lineage (read-only)

| Reference | Intended use |
|---|---|
| [cyd-diviner](https://github.com/techrote/cyd-diviner) | Actual CYD HAL and PlatformIO configuration, fullscreen visuals, touch, SDL2, GPIO26 audio and USB PCM/VLC. |
| [cyd-MHAC](https://github.com/techrote/cyd-MHAC) | [Audio #2](https://github.com/techrote/cyd-MHAC/pull/2) and [visual #4](https://github.com/techrote/cyd-MHAC/pull/4): bounded DSP, gesture exchange and adaptive rendering. These Draft/HOLD PRs are candidates, not automatically accepted dependencies. |
| [FM-1-VIBEWARE](https://github.com/techrote/FM-1-VIBEWARE) | Instrument lab structure, worker model and delivery contract. |
| [FM-1-CYDaux](https://github.com/techrote/FM-1-CYDaux) | Firmware profiles, MIDI, Wi-Fi transport and simulated interaction. |
| [FM-1-MHAC](https://github.com/techrote/FM-1-MHAC), [ZaaggenZ-FM1](https://github.com/techrote/ZaaggenZ-FM1) | Portable synthesis ideas and embedded DSP. |
| [MachineHumanAudioCybersemiotics](https://github.com/techrote/MachineHumanAudioCybersemiotics) | Research inspiration for cybernetic and semiotic instruments. |

The repositories remain independent. Inspect exact revisions, licenses and notices before adoption; access is not a reuse license. Prefer original code where rights or compatibility are unclear. No upstream writes.

## Delivery model

Develop portable C++ instrument cores, real CYD adapters and native Windows/Linux interactive evaluators. Deliver individual playable firmware candidates before attempting a collection launcher. Keep audio deadlines isolated from rendering, use bounded memory and queues, and design for one touch contact. Test the same core on host and target; host audio/screenshots are not hardware evidence.

**Status: implemented experimental population, Draft/HOLD.** Qualification is tied to exact source and artifact identities in the linked successor evidence. No physical tests or schedule activation are implied. No repository-wide license decision is asserted. Keep experimental implementation PRs Draft/HOLD pending independent qualification and owner approval. No automatic flashing or merges.

## Distributed architecture and performance

Owner's spare ESP32-S3/C3 modules and dual-CYD configurations are explicit targets for optional wireless compute offload. Local standalone instruments remain complete. Start with [Diviner physical characterisation #8](https://github.com/techrote/cyd-SYNTH-VIBEWARE/issues/8) and [heterogeneous cluster experiments #9](https://github.com/techrote/cyd-SYNTH-VIBEWARE/issues/9); compare real end-to-end performance and failure behavior before adoption.
