# Matched interactive field campaign (offline)

For the existing `cyd-multi-field-bench` schema-2 output, not the serial-only
60-batch profile. Uses unchanged `bench_capture.py` (Git blob
132be91971e09281aa8d0bc8d2929d3846322fe3). No hardware access or approval.

After separately authorized owner tests, save one UTF-8 log per run, starting
before `bench begin` and ending after `bench end`. Exclude pairing commands,
keys and credentials. Keep the same CYD, firmware, display and audio settings
within each comparison; separately record actual clocks, board revisions,
radio setup, authorization, instrumentation and environmental conditions.
Repeat each arm at least three times with unique labels and raw files; retain
adverse captures. Never reuse a log as another repetition.

Create a JSON manifest with this structure (replace dummy digests/identities):

```json
{
  "schema": 1,
  "board": "actual CYD revision",
  "firmware_sha256": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
  "arms": [
    {"label": "visual-local-1", "log": "local.log", "audio": "visual", "topology": "radio-off", "workers": [], "outage_slot": null},
    {"label": "visual-s3-1", "log": "s3.log", "audio": "visual", "topology": "offload", "workers": [{"kind": "s3", "board": "actual S3 revision", "firmware_sha256": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"}], "outage_slot": null}
  ]
}
```

    python field_campaign_capture.py campaign.json --out campaign-results.json

Use `radio-off` for fresh unconfigured local baseline, `radio-local` for
configured peers with application offload disabled, `offload` for normal
remote jobs and `outage` for an operator-observed interruption of one listed
worker. Worker entries are in slot order (0, 1), with kind s3/c3/cyd. Set
`outage_slot` to the interrupted slot only for an outage arm. Record actual
outage and rejoin times separately. These labels are operator declarations,
not hardware attestation; buffered batch rows contain no per-batch wall-clock
stamp, so the tool cannot infer outage/rejoin latency or which peer produced
an individual cohort. Compare clean and outage arms with identical worker
identities/order. The radio-local control is important: configured radio
cost is not the same thing as remote computation cost.

The tool checks header/manifest agreement, one complete run per comparison,
raw-log uniqueness, unique JSON object keys at every nesting level and
same-audio radio-off digest agreement. Distinct raw-log hashes are not proof
of independently acquired measurements. It preserves
parsed partial/mismatched runs in JSON with exit 2; malformed inputs are
rejected without a new report. Existing output is never overwritten. A
completed matching arm gets ratios against every matching reference, not
only the fastest reference: reference latency / arm latency (>1 is faster),
window duration ratio, frame-rate delta, audio-error delta and sampled
minimum heap delta. Radio-local and clean-offload controls are optional but
reported only for matching slot identities; absence is not a passed test.
Zero-denominator latency ratios are null. The original timing histograms,
cohort counts, peer counters and raw-log/manifest SHA-256 are retained.
A result with exit 0 means complete matching 32-bit digests, not physical
acceptance, full-grid equality, RF reliability or audio quality. Window audio
errors are not DMA underrun counts. Do not infer offload benefit from the
batch ratio alone; inspect window duration, frame/audio timing, fallback
counts and heap together. Physical evidence remains NOT RUN here.

Synthetic regression: `python -m unittest -v field_campaign_capture_test`.
