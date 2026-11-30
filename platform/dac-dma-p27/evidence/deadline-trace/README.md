# P27 service deadline trace — software-only evaluator (Draft/HOLD)

Frozen #33 `b56e6b320e34bfed6df4917c14b197fa6b8ba013`; separate successor parent `f027ddb0499ed0c0e4ee11c83ba8e5f3d87cfb77`. This is an offline analysis tool, not a recorder, target build, driver correction, safety controller, or physical acceptance. No consumer adoption or firmware.

The pinned P27 Session uses 128 frames at 24 kHz (see dma_session.hpp and idf_bridge.hpp). A serial worker's nominal service deadline is strictly before the next block boundary, exactly 16000/3 microseconds after release. This provisional diagnostic budget is not an electrical safety threshold or proof of DMA descriptor refill timing. Use integer thirds of microseconds to avoid accumulated rounded-period drift. Integer clock samples must be floor-quantized, already extended across wrap and in one clock domain; completion within a fractional microsecond of deadline is indeterminate. Equality is late. Actual capture must have a fixed planned epoch/count from the scheduler, not be reconstructed from the observed first/last row.

Input JSON example (synthetic only):
```json
{"schema":"p27-service-trace-v1","source_sha":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","artifact_sha256":"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb","origin":"synthetic","clock":"extended-monotonic-us-floor","frames":128,"sample_rate":24000,"epoch_us":100,"expected_blocks":1,"capture_dropped":0,"reported_underruns":0,"rows":[{"seq":0,"start_us":100,"finish_us":200}]}
```

Reproduce with Node.js (ES modules, no dependencies): `node test.mjs`.
Evaluate a recorded JSON from this directory:
```sh
node --input-type=module -e 'import fs from "node:fs"; import {analyze} from "./analyze.mjs"; const [file,source_sha,artifact_sha256]=process.argv.slice(1); console.log(JSON.stringify(analyze(JSON.parse(fs.readFileSync(file,"utf8")),{source_sha,artifact_sha256}),null,2))' trace.json EXPECTED_SOURCE_SHA EXPECTED_ARTIFACT_SHA256
```
The caller must establish actual source/artifact custody independently; matching declared identity strings does not verify provenance. The expected hashes must be from independently pinned receipts, not copied from the trace. Never use synthetic traces as target measurements. Rows represent serial worker service start/end, not DMA EOF; explicit reported underruns are recorder values, never inferred from missed deadlines. Missing sequence IDs or recorder drops make the capture incomplete even if observed timing is good. No observed misses is not an acceptance decision. A separate real target recorder must bound its own overhead, preserve sample-clock alignment and count dropped records; simultaneous display/touch and actual DMA EOF/queue and isolation must be measured separately before acceptance.

Author executed 19 synthetic test cases in a JavaScript runtime; no target or hardware execution. QA must independently run Node tests and review capture semantics before adoption. Continue the pending alternate-entry capture independent review; then one isolated hosted link when approved. No CI dispatch in this change.
