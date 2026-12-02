# P27 disable error propagation — research / Draft-HOLD

Parent 644983a8c076e2b355de303a8e1d65440d76b898; frozen #33 b56e6b320e34bfed6df4917c14b197fa6b8ba013 and #17 bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774 are not changed.

Pinned ESP-IDF v5.4.2 f5c3654a1c2d2a01f7f67def7a0dc48e691f63c0, dac_continuous.c blob b3f8f9c25e01c374879dd5b3479e8d64b5327dc8. The disable routine discards return codes from esp_intr_disable, dac_priv_disable_channel and esp_pm_lock_release. Their esp_err_t signatures were checked in exact SDK headers (60e357618722068e309082fbdd022a48c99c86ac, 70dcf5538aa067a42303de13364e4fd3b12a2fbf, cb6919084bbb18d10762e5b48b6df0e7e7d771b5); dac_dma_periph_disable is void. The existing IdfBridge stop returns the SDK result and retains its handle. A false success at this boundary obscures a partial shutdown.

The proposed build-local overlay retains the first non-OK return while attempting the remaining original operations in original order, if those operations return. It does not add retries, deletion, rearm, locks, or timeouts. It accepts only the exact QA056 post-neutral-overlay blob 0221c5496a4af08cc5af3ff6d33689ac17479216 and writes a separate new file, never overwriting its input. No SDK implementation is bundled; upstream SDK remains Apache-2.0 with notices retained in original source. Not wired into any target workflow.

Reproduce with Python 3 and GCC/Clang:
    python3 test_disable.py /path/to/pristine/dac_continuous.c
After separately reproducing the accepted R9/R11/neutral transformations in an isolated SDK checkout:
    python3 disable_errors.py /path/to/post-neutral/dac_continuous.c /tmp/new-disable.c

Executed author evidence: 746-byte connector-read exact upstream disable function transcribed locally (Git blob c0c77c528d5ff6ed7360d5b975a39652c995d64e), exercise() called directly against it, GCC14.2 and Clang17 ASan/UBSan, PM off/on: 4 positive processes x48 modeled mask/error combinations plus null/repeat refusals; all four predecessor processes rejected false success at interrupt failure (exit 42). Six malformed/repeated-function refusals across compilers and wrong full-blob pin refusal. Full SDK CLI and target link not executed: local Git DNS unavailable and ESP-IDF/Xtensa tools absent. This is a sequential SDK-shaped fault model, not target execution or analog safety evidence.

The original operation ordering and software flags are unchanged, which is deliberately NOT proof of successful physical shutdown or resource ownership. A returned error requires retaining quarantine and external isolation; a returned OK does not prove output isolated. Lower-level ignored results (e.g. rtc_gpio_deinit), critical-section stalls, callback lifetime and actual cache safety remain unresolved. No general SDK concurrency guarantee. Independent review must inspect whether continuing best-effort operations after an interrupt failure is appropriate under the P27 external isolation and lifetime contract; full exact overlay reconstruction, actual linked witness, and failure-to-supervisor bridge qualification precede any integration. No activation, flash, merge or physical intervention.
