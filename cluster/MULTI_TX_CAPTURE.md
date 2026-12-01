# Offline TX diagnostic capture (HYBRID062)

Draft/HOLD successor of HYBRID061. Only for logs from a separately approved
schema-1 diagnostic firmware. Does not read serial ports, flash, pair or restart
boards. The accepted #39 package does not emit these records.

After the separately authorized owner procedure in MULTI_TX_DIAGNOSTIC.md,
retain the private UTF-8 serial capture and exact firmware SHA-256. Use a new
output filename (the tool refuses to overwrite existing evidence):

    python tx_diag_capture.py capture.log --firmware-sha256 <actual-64-hex-digest> --out tx.json

The JSON contains the raw-log digest, operator-supplied firmware digest,
line numbers, sampled outstanding flag, sampled age and pending-slot mask.
Unrelated text is not copied. Keep provisioning commands out of logs anyway.
Malformed/unknown-schema diagnostic lines, idle with nonzero age, out-of-range
fields and absent diagnostics are rejected, not silently interpreted as idle.
A legacy log can still be processed using the appropriate original capture tool.

Multiple observations of outstanding=1 do not identify a single send; there
is no send ID or sample timestamp. Age is advisory and not RF latency, callback
loss, occupancy fraction, application ACK timing or proof of physical provenance.
Use the raw private log and owner setup notes for contextual interpretation.
Do not change recovery policy based on this report alone.

The unchanged bench_capture.py and transport_capture.py accept the extra lines
without changing their matched-workload results. Run `python -m unittest -v tx_diag_capture_test` in cluster/ for synthetic compatibility and
negative controls. No target compile or physical execution is implied.
