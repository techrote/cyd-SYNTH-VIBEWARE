# Serial-only mixed-peer capture (cyd-multi)

This offline utility is for the M4b 60-batch serial-only profile, not the interactive
64-batch field benchmark. The source format was checked at
4a358635e04051368495a65d3808653296fb2180, multi_main.cpp blob
4cf291232ea8bd04db0cefd029c78ffd101835eb. No firmware changes or physical approval.

After separately authorized owner evaluation, save one raw UTF-8 log per arm,
from the exact run-start message through the automatic final status. Do not
include multiple runs or request additional status after completion in the same file.
Keep provisioning secrets out of logs. Use the same CYD firmware and board,
matched settings, and separate fresh sessions for changed peer profiles.
Record auxiliary firmware/board identities and outage event times separately.

    python multi_serial_capture.py --capture local local.log --capture s3 s3.log --capture c3 c3.log --capture mixed mixed.log --capture mixed-outage outage.log --firmware-sha256 ACTUAL_64_HEX_SHA256 --board "actual CYD revision" --out results.json

Local plus at least one remote arm is required; all five are recommended.
Repeat independently with new output paths, retain every adverse/incomplete
raw capture, and do not silently discard failures. Exit 2 means rejection;
no successful result is written for incomplete/mismatching runs. Existing
output is never overwritten. This is not a serial acquisition or flashing tool.

The output retains 60 ordered seeds per arm, firmware match flags (required
to be 1), matching grid digests, batch elapsed and separate local-verification
compute summaries (nearest-rank p50/p95/p99/max/sum), cohort counts and lifetime
terminal counters/heap. A one-peer arm may complete both cohorts remotely.
Compare elapsed distributions against the matched radio-off arm; local
verification time excludes scheduling, radio and logging and is NOT whole-batch
latency. Discovery, inter-batch gaps and verification are outside elapsed timing.
Terminal counters are cumulative; do not use them as interval rates.
Node labels/outage events and firmware identity are operator supplied, not
attested. Digest equality is a noncryptographic witness, not proof of RF,
peer identity, loss/jitter, or display/audio coexistence. See the separate field
benchmark for that workload. Physical measurements remain NOT RUN here.

Synthetic fixtures: python -m unittest -v multi_serial_capture_test
