# P27 alternate-entry capture — Draft/HOLD

Parent evidence: 8d9b84e47f3eba5c559bd20ed0af240b64898f5b. Frozen source b56e6b320e34bfed6df4917c14b197fa6b8ba013 and QA056 archive 15362305367 remain unchanged. `baseline-triage.json` is the prior actual archive classification receipt (SHA256 0900611091d0c7e3c6468a84538e355246feb38a6807779ebbc45ff66bd93348), not new target evidence.

Executed locally: `python3 -m unittest -v test_capture` (5/5 methods PASS, Python 3.13.5, GNU binutils 2.44). Synthetic ELF32 section mapping/refusal controls, actual x86 GNU objdump alternate-entry plumbing, and actual prior review receipt selection: 19 distinct instruction starts and 4 literal words. No Xtensa decoder available locally; no actual ELF in frozen nonfirmware artifact. No target execution or complete CFG proof.

At the next independently reviewed and authorized successor link, after `elf.sha256`, `symbols.txt`, `disassembly.txt` and `iram-audit.txt` have been created from the SAME build, run from repository root:

```sh
python3 platform/dac-dma-p27/evidence/cache-edge-triage/capture.py "$b/cyd_dma_p27.elf" p27-receipts > p27-receipts/alternate-entry.json
```

Do not publish ELF or BIN. Output is bounded to 64 sites, each instruction window at most 24 bytes and each literal 4 bytes, with ELF and text receipt digests. Addresses are derived from that build's audit, not hard-coded baseline PCs. Validate target objdump binary-mode compatibility first; failure is a diagnostic blocker, not a waiver. Capture starts at requested PC, not at a preceding symbol. Truncated windows are not complete control flow. Raw slicing removes symbol/literal context; compare against full linked listing and actual ROM/callback/data provenance. Receipt hashes identify inputs but do not themselves prove the text came from the supplied ELF; use a single trusted build invocation. All REVIEW rows retained and cache safety always BLOCKED. No alteration of existing screen or physical HOLD. QA independently reviews before adoption. No CI dispatched in this sprint.
