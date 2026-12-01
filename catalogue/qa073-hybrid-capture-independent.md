# QA073 — independent HYBRID069 capture toolkit qualification (2026-12-01)

Claim #7 comment 7325379143. QA base d78af852c15231786e8a7b938f81e534d50637e3. Live #17 bf4a9dff, #39 688975be, #40 b9f86bd0, #41 8666e662 and #36 c13f7111 unchanged at intake. #42 qualification head 389285b129f75f8345c00f38cd4d825059a5ceb6; toolkit source 50edb1dd4ec9528c88f35b46174021e676149631. #43 remains separate diagnostic author qualification; Integration's compatibility witness and HYBRID072 admission-manifest claim not duplicated. Wrapper byte access remains blocked per #7 comment 7324728781.

## Independently executed evidence

Downloaded actual Windows evidence artifact 15519766916 from run 46708291542, job 142860440466: metadata digest matched locally computed SHA256 a8c71374f651d852dfe634e420f6ad7d2dc909fe2c9c3e18a96dc4c42d8d0a03, 38460 bytes. Outer CRC PASS, inner owner-capture.zip CRC PASS; 132455 bytes, SHA256 f186497c34e2b5a97594e3aae0de8cbe6446aaa1df91e3d7a5200a2a855047f4. Read actual build/verify receipts and extracted-tests.txt: 10/10 Windows modules, 51 tests, zero failures. Live job steps successful. Author Windows execution, not independently launched Windows.

Extracted the actual package under a fresh local spaced path. 26/26 payload sizes, SHA256 and computed Git blob IDs matched manifest; separately fetched each of the 26 cluster/ paths at exact payload source, matching every locally computed Git blob. No firmware or device access. Independent Python 3.13.5 Linux execution:

    cd '/tmp/qa073 capture'
    python -m unittest discover -p '*_test.py' -v

51/51 tests passed in 24.068 seconds, all ten modules. No accepted instrument/target reruns.

## Additional independent evidence-provenance controls

Executed in the extracted directory with Python 3.13.5, using package fixtures. Distinct input paths containing identical raw bytes can pass transport_pair_compare.py; all four labels are emitted with only two distinct raw digests. The program already explicitly disclaims independent capture provenance, so this does not invalidate arithmetic or imply fraud; it is an avoidable ambiguity in a prospective owner performance evidence workflow. The stronger field campaign parser already rejects duplicate raw capture digests. Also observed field campaign JSON duplicate keys accepted with last-value-wins despite strict final key sets. An existing paired output was refused with exit 2 and retained byte-for-byte.

Reproduction (synthetic only, not physical):

```python
from pathlib import Path
import tempfile, json, subprocess, sys
from transport_pair_compare_test import fixture
from field_campaign_capture_test import fixture as field_fixture
from field_campaign_capture import read_campaign
with tempfile.TemporaryDirectory(prefix='qa073 provenance ') as d:
    p = Path(d)
    inputs = fixture()
    inputs['radio-local'] = inputs['local']
    inputs['c3'] = inputs['local']
    args = [sys.executable, 'transport_pair_compare.py', '--count', '4',
            '--warmup', '1', '--out', str(p/'pair.json')]
    for label, data in inputs.items():
        log = p/(label+'.txt')
        log.write_bytes(data)
        args.append(f'{label}={log}')
    result = subprocess.run(args, capture_output=True)
    report = json.loads((p/'pair.json').read_text())
    assert result.returncode == 0
    assert len(set(report['capture_sha256'].values())) == 2
    before = (p/'pair.json').read_bytes()
    assert subprocess.run(args, capture_output=True).returncode == 2
    assert (p/'pair.json').read_bytes() == before
    (p/'local.log').write_text(field_fixture())
    doc = {'schema':1,'board':'expected-board','firmware_sha256':'a'*64,
           'arms':[{'label':'local','log':'local.log','audio':'visual',
                    'topology':'radio-off','workers':[],'outage_slot':None}]}
    raw = json.dumps(doc)
    path = p/'campaign.json'
    path.write_text(raw)
    good = read_campaign(path)
    path.write_text(raw.replace('"board": "expected-board"',
                   '"board": "contradictory-board", "board": "expected-board"'))
    bad = read_campaign(path)
    assert good[0]['board'] == bad[0]['board'] == 'expected-board'
    assert good[1] != bad[1]
```

Disposition: exact source-package custody PASS; independent extracted Linux toolkit tests PASS; author Windows extracted execution PASS. Recommend optional offline source-tooling admission only with explicit limitation: no independently authenticated capture or physical performance claim. Route two provenance hardening items to HYBRID, not QA implementation: reject duplicate capture digests or explicitly classify a separately requested replay mode; reject duplicate JSON keys at all nesting levels in field campaign manifest. Until corrected and independently tested, do not treat ambiguous/repeated-input reports as distinct physical campaign arms. No need to invalidate prior #39 acceptance, repeat target matrix, or alter frozen source. Independent Windows execution, #43 diagnostic admission, wrapper parity, speech DC successor, rights and physical/release/mainline gates remain separate. No merge, release, flash or automation change.

Next: consume scoped HYBRID successor if published; independently assess #43 exact target map receipts and changed adapter semantics, without duplicating Integration's compatibility harness. Wrapper remains blocked on exact private bytes.
