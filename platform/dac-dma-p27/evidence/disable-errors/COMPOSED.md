# Composed SDK disable / bridge / shutdown supervisor witness

Research only. Parent 1654e99173228c563c4a249b322fda1f76abb61a; frozen #33 and #17 unchanged. Uses exact P27 IdfBridge and Session source, QA054 supervisor from detached custody commit 2a6126b1b387f8093444b0a86b42d02e61d9e3fd, and exact ESP-IDF v5.4.2 disable body transformed by the existing disable_errors.py. No SDK source bundled; original Apache-2.0 SDK obtained separately. This fixture does not adopt the overlay into a target.

From this directory, with Python 3, g++ and clang++:
    python3 test_composed.py /path/to/pinned/dac_continuous.c /path/to/p27/platform/dac-dma-p27 /path/to/shutdown-supervisor-witness

The first argument also accepts the exact extracted disable body by Git blob identity. Other inputs are pinned in the script (mock esp_attr.h and sdkconfig.h are host-only stubs). Local run used exact transcribed body and exact hash-verified bridge, session, mock driver declaration, supervisor and transform script, with minimal host macro stubs. Full SDK extraction route not executed locally.

Executed g++ and clang++ ASan/UBSan: PM off 20 cases and PM on 22 cases each (84 total). Eight returned-result masks per configuration; every modeled shutdown stage blocked once with no injected error and once with all available errors, released only after supervisor deadline. All four unpatched controls fail at interrupt-disable error with exit 42. Both returned errors and late returns quarantine permanently; timely success retains ownership. No repeat stop/start, rearm or renewed progress. A simulated late callback refills midpoint only in a stand-in descriptor with retained context. This is not proof that actual interrupts cease or a real DMA write is safe after failure.

Host condition-variable stalls are synthetic; no target clock, electrical, critical section, concurrency, or SDK bound is inferred. In particular the modeled critical enter/exit does not model interrupt masking. Independent review must assess actual lower-level failure handling and callback lifetime, actual SDK reconstruction/link, cache edges and stock-board isolation before adoption. No flash, firmware, merge or physical intervention.
