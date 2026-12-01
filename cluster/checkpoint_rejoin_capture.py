"""Offline CHECKPOINT panel state-admission/fallback/rejoin witness."""
import argparse
import hashlib
import json
import re
from pathlib import Path

import checkpoint_capture as cp

NAMES = ('before', 'outage_transition', 'settled_outage', 'rejoin_transition', 'after')
MIN_US = 1_000_000  # observation window, not recovery SLA


def analyse(log, digital=False):
    width = 3 if digital else 2
    groups, pending, indices = [], [], []
    for no, raw in enumerate(log.splitlines(), 1):
        line = raw.strip()
        if line.startswith(('M18 checkpoint visual-only', 'M28 checkpoint DIGITAL ONLY',
                            'peer configured;')) and (groups or pending):
            raise ValueError('boot or session change inside capture')
        if not line.startswith('CHECKPOINT_'):
            continue
        pending.append(line)
        indices.append(no)
        if len(pending) == width:
            groups.append(('\n'.join(pending) + '\n', indices))
            pending, indices = [], []
    if pending or len(groups) != 6:
        raise ValueError('exactly six complete panel meter groups required')
    windows = {}
    for i, name in enumerate(NAMES):
        w = cp.window(groups[i][0] + groups[i+1][0], 'panel', 'outage', digital)
        if w['elapsed_us'] < MIN_US:
            raise ValueError('each observation window must be at least one second')
        for key in ('local_seq', 'remote_seq', 'saved'):
            if w['end_state'][key] < w['start_state'][key]:
                raise ValueError('sequence reset/wrap: ' + key)
        windows[name] = w
    before, loss, quiet, join, after = windows.values()
    states = [before['start_state']] + [w['end_state'] for w in windows.values()]
    flags = [before['start_flags']] + [w['end_flags'] for w in windows.values()]
    if any(s['saved'] > min(s['local_seq'], s['remote_seq']) for s in states):
        raise ValueError('saved sequence exceeds local or remote sequence')

    def stream(w):
        a, b, d = w['start_state'], w['end_state'], w['delta']
        return bool(d['rx'] and d['admitted'] and b['remote_seq'] > a['remote_seq']
                    and b['saved'] > a['saved'] and d['frames'])

    q0, q1, qd = quiet['start_state'], quiet['end_state'], quiet['delta']
    catchups = loss['delta']['caught_up'] + qd['caught_up']
    colds = loss['delta']['cold'] + qd['cold']
    checks = {
        'panel_enabled_online_at_boundaries': all(f['online'] and f['enabled'] for f in flags),
        'no_contact_at_boundaries': all(not s['contact'] for s in states),
        'remote_and_admission_before': stream(before),
        'settled_local_progress': bool(not qd['rx'] and not qd['admitted'] and not qd['caught_up']
                                       and not qd['cold'] and q0['remote_seq'] == q1['remote_seq']
                                       and q0['saved'] == q1['saved'] and not q0['target'] and not q1['target']
                                       and q1['local_seq'] > q0['local_seq'] and qd['slices'] and qd['frames']),
        'remote_and_admission_after': stream(after),
        'no_additional_loss_outside_transition': all(not w['delta']['cold'] and not w['delta']['caught_up']
                                                    for w in (before, join, after)),
    }
    observation = 'not_demonstrated'
    if all(checks.values()):
        if catchups == 1 and colds == 0:
            observation = 'warm_catchup_observed'
        elif catchups == 0 and colds == 1:
            observation = 'cold_fallback_observed'
    return {'schema': 1, 'digital': digital, 'observation': observation,
            'checks': checks, 'loss_caught_up': catchups, 'loss_cold': colds,
            'source_lines': [g[1] for g in groups], 'windows': windows,
            'limits': 'Panel counter observations only. Operator-controlled outage; no proof of cause, continuous flags, exact recovery latency, RF, state equality, rendered pixel identity or DAC/audio behavior.'}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--panel', type=Path, required=True)
    ap.add_argument('--panel-board', required=True)
    ap.add_argument('--panel-sha256', required=True)
    ap.add_argument('--digital', action='store_true')
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args()
    try:
        if not args.panel_board.strip() or not re.fullmatch(r'[0-9a-fA-F]{64}', args.panel_sha256):
            raise ValueError('invalid board or image digest')
        if args.panel.resolve() == args.out.resolve():
            raise ValueError('input and output must differ')
        data = args.panel.read_bytes()
        report = analyse(data.decode('utf-8'), args.digital)
        report.update(panel_board_operator_reported=args.panel_board,
                      panel_firmware_sha256_operator_reported=args.panel_sha256.lower(),
                      panel_log_sha256=hashlib.sha256(data).hexdigest())
        with args.out.open('x', encoding='utf-8') as f:
            json.dump(report, f, indent=2, allow_nan=False)
            f.write('\n')
    except (OSError, ValueError, UnicodeError) as exc:
        ap.error(str(exc))
    return 0 if report['observation'] == 'warm_catchup_observed' else 2


if __name__ == '__main__':
    raise SystemExit(main())
