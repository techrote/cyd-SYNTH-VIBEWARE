"""Offline schema-1 TX status capture; no device access or raw-log export."""
import argparse
import hashlib
import json
from pathlib import Path
import re

LINE = re.compile(r'tx_diag schema=1 outstanding=([01]) age_us=([0-9]{1,19}) queued_mask=([0-3])', re.ASCII)


def parse(text):
    samples = []
    for lineno, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.split()[0] != 'tx_diag':
            continue
        match = LINE.fullmatch(line)
        if not match:
            raise ValueError(f'invalid TX diagnostic at line {lineno}')
        outstanding, age, mask = map(int, match.groups())
        if age > 2**63-1 or (not outstanding and age):
            raise ValueError(f'inconsistent TX diagnostic at line {lineno}')
        samples.append(dict(line=lineno, outstanding=outstanding, age_us=age, queued_mask=mask))
    if not samples:
        raise ValueError('no schema-1 TX diagnostics (legacy or incomplete capture)')
    return dict(samples=samples, outstanding_samples=sum(s['outstanding'] for s in samples),
                max_observed_age_us=max(s['age_us'] for s in samples),
                queued_samples=sum(bool(s['queued_mask']) for s in samples))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('log', type=Path)
    p.add_argument('--out', required=True, type=Path)
    p.add_argument('--firmware-sha256', required=True)
    args = p.parse_args()
    if not re.fullmatch(r'[0-9a-fA-F]{64}', args.firmware_sha256):
        p.error('firmware SHA-256 must be 64 hex digits')
    try:
        raw = args.log.read_bytes()
        report = dict(schema=1, firmware_sha256=args.firmware_sha256.lower(),
                      log_sha256=hashlib.sha256(raw).hexdigest(),
                      evidence='operator-supplied advisory samples; not verified physical provenance',
                      limitations='No send identity, interval, callback-loss or RF latency inference.',
                      **parse(raw.decode('utf-8', errors='strict')))
        with args.out.open('x', encoding='utf-8') as fp:
            json.dump(report, fp, indent=2)
            fp.write('\n')
    except (OSError, ValueError) as exc:
        p.exit(2, f'capture rejected: {exc}\n')


if __name__ == '__main__':
    main()
