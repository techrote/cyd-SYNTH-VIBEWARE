# Proposed multi-node transmit diagnostic (HYBRID061)

Draft/HOLD; not incorporated in the accepted #39 package. No target compile or physical evidence yet.

The existing status command adds one advisory line for cyd-multi, cyd-multi-field and the multi-field benchmark profile:

    tx_diag schema=1 outstanding=1 age_us=3000000 queued_mask=2

outstanding is the sampled SDK send-ownership flag, not application ACK state. age_us is elapsed monotonic microseconds since admission of that send (zero if idle); queued_mask bit 0/1 identifies a not-yet-submitted frame for that peer slot. The SDK callback can clear busy immediately after sampling; the line is not a synchronized radio trace. No keys, peer addresses or payloads are logged. No changes to busy ownership, retries, deadlines, pairing or radio lifecycle. Sampling is only on the existing status path, not the audio task or timed benchmark loop.

Owner evaluation, only after separate hardware/firmware authorization:

1. Start with local, radio-off and audio disarmed; record exact source, firmware/profile, board and toolchain. Run status twice; expect outstanding=0, age_us=0, queued_mask=0.
2. With the existing explicitly authorized pairing workflow, compare S3-only, C3-only and mixed peers. Obtain status before/after the existing matched-batch visual and optional audio tests; status is suppressed while bench runs. Preserve raw logs, excluding pairing credentials. Record local/remote counts, retries, audio write errors, frame counts, control maxima and heap.
3. With peers initially working, exercise an owner-controlled worker outage and restoration, then local and remote commands. Compare repeated status lines, progress of local batches and touch/display responsiveness; audio only if separately authorized. A missing peer or RF loss need not withhold the SDK completion callback. Do not equate an application timeout with a stuck SDK send.
4. If outstanding remains 1 and age increases over repeated status samples, use local for continued standalone service (and mute/BOOT as appropriate). Unsubmitted peer frames should clear; outstanding may remain set. Do not force-clear busy, repeatedly initialize radio or treat remote as recovery. If no callback ever arrives, stop the remote experiment; any reboot/reprovisioning uses the existing owner-approved procedure and fresh epochs. Record the outcome and distinguish spontaneous completion from restart recovery.

Run the exact-source modeled witness from cluster/: python multi_tx_diag_test.py, optionally --sanitize or --cxx clang++. It checks mocked callback timing, not actual RF, SDK task concurrency, audio deadlines or hardware behavior. The previous HYBRID060 witness is pinned to its original source and must be run at that parent, not silently repinned. Target build and independent review are required before inclusion in a future cumulative candidate.
