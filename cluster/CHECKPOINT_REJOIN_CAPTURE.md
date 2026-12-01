# CHECKPOINT recovery observation (optional offline tool)

Draft/HOLD. No firmware or hardware actions in this tool. Requires Python 3 and
the unchanged checkpoint_capture.py in the same directory. It complements,
not replaces, the matched panel/worker aggregate measurements in README M25/M29.

## Owner-operated six-boundary campaign

Only on separately authorized, already installed and configured hardware.
Use the same running panel and worker, trusted LAN, same session, no reboot,
no new peer configuration, no touch or panel local/remote changes. Record
the actual board, firmware hashes, worker identity and operator intervention
times separately. Never include credentials in captured logs.

1. Record panel meter #1 during stable remote operation.
2. After at least one second with new checkpoint admissions, record #2.
3. Owner interrupts worker stream (without reboot), waits for local recovery
   and records #3 at least one second after #2.
4. Keep the worker stream interrupted; after at least one second record #4.
5. Owner resumes the same worker/session; allow remote operation to settle,
   then record #5 at least one second after #4.
6. With new checkpoints admitted, record #6 at least one second after #5.

Capture exactly six complete METER/PANEL pairs in order, or six complete
METER/PANEL/DIGITAL triplets for M28. Wait for the final meter row before
issuing another command. Keep the entire log unchanged. No operator action
or actual recovery time is inferred from the meter boundary timestamps.

    python checkpoint_rejoin_capture.py --panel panel.log --panel-board "actual CYD" --panel-sha256 <actual-image-hash> --out rejoin.json

Add --digital for M28. Outputs are exclusive-create. Exit 0 = warm catch-up
counter observed; exit 2 = cold fallback or not demonstrated (inspect JSON);
other nonzero errors indicate malformed/unusable inputs or I/O failure
(argparse also returns 2; check whether a new report was written).

Before and after require accepted RX, advanced remote and saved sequences,
new admissions and frame progress. Settled outage requires no accepted RX,
admissions or new loss events, unchanged remote/saved sequences, no pending
catch-up target, and advancing local sequence, slices and frames. Exactly one
catch-up or cold loss is distinguished in the outage transition. Boundaries
must be enabled/online and untouched. These conservative criteria are not a
recovery SLA: a valid but differently timed capture may not demonstrate them.

The follower accepts a full checkpoint only when fresh, within 20 ticks;
saved-state fallback additionally requires age below 600 ms. A warm witness
does NOT prove identical state, causal outage, continuous enablement, exact
latency, rendered pixels, RF goodput or acoustic/DAC behavior. Digital
counters are the existing logical-clock metrics only. Cold observations
must not be silently dropped. Preserve raw log and report together.

    python -m unittest -v checkpoint_rejoin_capture_test

Synthetic fixtures only. Physical, independent adoption and release HOLD.
