# HYBRID owner capture bundle (Draft/HOLD)

The accepted #39 Windows evaluator remains unchanged. This separate optional source-only toolkit brings together six capture/analysis tools, four parser dependencies, ten synthetic regression modules and six guides. It contains no firmware, binaries, pairing credentials or physical evidence. It requires Python 3.10+; no third-party packages or connected hardware are needed. No independent adoption is asserted.

## Build from exact source

Use an authorized repository checkout containing commit `50edb1dd4ec9528c88f35b46174021e676149631` and this builder. Export raw source (do not rely on a CRLF-translated checkout). Example from PowerShell, with the builder path adjusted to your checkout:

```powershell
git -c core.autocrlf=false -c core.eol=lf archive --format=zip --output=owner-source.zip 50edb1dd4ec9528c88f35b46174021e676149631 cluster
Expand-Archive owner-source.zip 'owner raw source'
python cluster/owner_capture_bundle.py build 'owner raw source/cluster' owner-capture.zip
python cluster/owner_capture_bundle.py verify owner-capture.zip
Expand-Archive owner-capture.zip 'owner capture tools'
Push-Location 'owner capture tools'
python -m unittest discover -p '*_test.py' -v
Pop-Location
```

The builder checks each raw Git blob against the fixed 26-file inventory read from that commit. It generates a stored ZIP with fixed ordering, timestamps and file modes, plus `capture-bundle.json` containing the source commit, Git blob IDs, byte sizes and SHA-256 hashes. It refuses existing output, missing or changed source, extra or duplicate archive entries, unsupported ZIP member types and mismatched receipts. Verification must use the trusted builder, not a copy supplied inside an untrusted ZIP. The builder itself is intentionally outside the payload. Preserve the printed archive SHA-256 externally. Do not use successful synthetic tests as evidence of physical RF, touch or audio.

## Evidence output protection

HYBRID068 replaces the two older transport/benchmark output writers with exclusive creation. Use fresh report paths. The benchmark requires both its JSON and derived CSV paths to be unused and distinct; an interrupted or racing two-file write can leave an incomplete new pair, not overwrite an existing file. Preserve and inspect both files; retry with fresh names. A failed matched-workload comparison still retains the adverse report pair. The accepted #39 package retains its old writers: do not use those with an existing report path or a raw-log path. No accepted evaluator has been modified.

## Scope and limitations

The fixed pins refer to the detached successor, not #39, and do not imply that HYBRID061 firmware diagnostics are present in accepted binaries. Some tools require the exact matching diagnostic firmware; consult each guide. This package is optional tooling only. Independent exact-source assembly, extracted payload regression and Windows evaluation remain required before coordinated distribution. No flash, release or mainline promotion is authorized. Source identities do not establish operator hardware identity or physical results.
