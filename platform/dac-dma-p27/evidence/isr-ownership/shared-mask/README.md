# P27 shared interrupt allocator masking witness — Draft/HOLD

Separate read-only software witness from detached parent 3eae1f399b5536b11702b5eca1906b0b15e2ed12; frozen #33/#17 untouched. ESP-IDF v5.4.2 f5c3654a1c2d2a01f7f67def7a0dc48e691f63c0, components/esp_hw_support/intr_alloc.c blob f3513163be8451b7fbc27c931cd23ee7537600f7 (Apache-2.0, SDK bodies not redistributed here). DAC driver b3f8f9c25e01c374879dd5b3479e8d64b5327dc8 uses ESP_INTR_FLAG_SHARED in both cache configurations and allocates via esp_intr_alloc; ESP32 dac_dma.c 8402fa27091caaae9e78e943f0ee0422a208c9f3 returns the I2S peripheral IRQ.

## Consequential clarification

The earlier direct-handler witness intentionally bypasses the shared dispatcher; it is not a demonstration of a late DAC callback after successful interrupt disable. In the pinned SDK, shared_intr_isr holds the allocator spinlock throughout the handler calls. esp_intr_disable acquires the same spinlock before marking that shared registration disabled. Conditional on normal lock semantics, successful return therefore excludes subsequent dispatch to that registration until re-enabled and serializes with already admitted shared handler execution. This is a useful software admission barrier, not a hardware DMA drain. The lock acquisition can itself be delayed by a stalled callback (including another shared handler); no upper time bound follows. Disable routes external sources using the vector's owning CPU, whereas the internal register branch refuses the wrong CPU. An enabled peer on the same source can keep the source routed. The allocator does not acknowledge peripheral status. Do not infer a physical CYD conflict from synthetic peers.

## Reproduce

On Linux with Python 3, GCC and Clang, run:

    python3 run_mask.py /path/to/pinned/components/esp_hw_support/intr_alloc.c

Or pass exact extracted disable and shared dispatcher bodies as two arguments (Git blob pins in runner). Local execution used this excerpt route with exact upstream text verified from connector. Full-file positive reproduction NOT RUN; wrong full source, wrong disable and wrong dispatcher rejected (exit 1).

Actual GCC 14.2 and Clang 17 C++17 ASan/UBSan: 83 cases each, 166 total: 72 shared routing/status/affinity cases, eight nonshared external/internal cases, two synchronized cross-core contention cases and one null handle per compiler. The two contention cases per compiler hold the modeled shared handler active, demonstrate failed mutex try_lock in the disable path, then release and verify later dispatch skips the disabled registration while an enabled peer remains callable. These are exact SDK control-flow bodies compiled with host mutex/condition-variable/interrupt route stubs; not target spinlock, hardware interrupt or timing tests. Explicit later dispatcher calls exercise the software admission check, not actual delivery after source disconnection.

## Consequences for integration

Retain independent isolation and resource quarantine, no automatic deletion/rearm. Review the preceding dac_dma_periph_disable reset/stop sequence (occurs before allocator masking) and its overlap with active handler, target critical-section behavior, peripheral acknowledgment, descriptor ownership, and target compile/map/cache evidence. Compose callback gate with QA054 supervisor and startup/mute/drain parity separately; do not suppress required interrupt acknowledgment with an ad-hoc ISR entry guard. No actual target compile, hardware, release, flash or physical authorization.
