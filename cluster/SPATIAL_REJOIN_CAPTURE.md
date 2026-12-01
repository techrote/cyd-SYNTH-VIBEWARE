# SPATIAL owner fallback/rejoin observation

Optional offline companion to `spatial_capture.py`. The existing two-boundary
outage arm remains useful for aggregate resource comparisons, but cannot show
that a working remote stream was followed by a settled local interval and then
a new remote stream. This tool checks that sequence of *observed panel counters*.
It does not change firmware or require serial access.

## Collection (owner only, after separately authorized board preparation)

Use one uninterrupted CYD panel serial capture from an approved SPATIAL light or
reaction profile and one configured S3 or C3 worker. Retain the actual firmware
image hashes, board identities and separate operator event notes. Keep the panel
online and remote enabled; do not touch, reconfigure, issue `local`, reboot or
change epoch during the campaign. Send `meter` exactly six times, waiting for
complete meter groups each time:

| Group | Operator phase |
|---|---|
| 1 | Remote stream stable; begin reference |
| 2 | At least 1 s later; end reference |
| 3 | After authorized worker-side interruption and settled local fallback; begin outage window |
| 4 | At least 1 s later, before restoring worker stream; end outage window |
| 5 | After owner restores the same configured worker stream and remote view stabilizes; begin rejoin observation |
| 6 | At least 1 s later; end rejoin observation |

Keep the transitions between 2–3 and 4–5 in the same log; no exact time of
failure or recovery is inferred. Record actual operator actions separately.
The pinned SPATIAL freshness lease is 200 ms; the 1 s minimum is an observation
protocol, not a required recovery bound. If a same-session stream cannot resume,
retain the adverse log instead of re-pairing or rebooting the panel to obtain a
positive result. Use a new capture for the next attempt.

Run with actual image digests and board identities (replace placeholders):

```text
python spatial_rejoin_capture.py --model reaction --panel-board "CYD revision" --panel-sha256 PANEL_SHA256 --worker-board "S3 revision" --worker-sha256 WORKER_SHA256 --log panel.log --out rejoin.json
```

Exit 0 means all six observation predicates hold; exit 2 with a new JSON report
means structurally valid but the pattern was not demonstrated. A parse or I/O
error also exits nonzero, without a new report. Existing evidence is never
intentionally overwritten. The five adjacent windows retain their original
SPATIAL interval metrics and validate counter continuity even in transitions;
line numbers refer to the raw log SHA-256. Before/after windows require accepted
packets and completed remote frames. Settled outage requires zero accepted
packets and remote frames plus completed local frames and local steps. Boundary
flags must show online/enabled and no contact. The report never establishes
continuous flags, actual worker identity, RF loss, event-level latency, exact
state equivalence, or acoustic output. This is not a physical PASS gate by itself.

Native synthetic regression: `python -m unittest -v spatial_rejoin_capture_test`.
The existing single-window resource analysis and accepted firmware remain unchanged.
