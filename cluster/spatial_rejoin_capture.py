"""Offline six-boundary SPATIAL fallback/rejoin witness (no serial or radio I/O)."""
import argparse
import hashlib
import json
import re
from pathlib import Path

import spatial_capture as spatial

# The actual SPATIAL receiver freshness lease is 200 ms. Use a longer
# observation window, not a claim about the maximum recovery latency.
MIN_WINDOW_US = 1_000_000
PHASES = ('before', 'settled_outage', 'after_rejoin')
NAMES = ('before', 'outage_transition', 'settled_outage', 'rejoin_transition', 'after_rejoin')


def groups(log, reaction):
    count = 3 if reaction else 2
    rows, numbers, snapshots = [], [], []
    for line_no, raw in enumerate(log.splitlines(), 1):
        line = raw.strip()
        if line.startswith('Spatial visual-only') and (rows or snapshots):
            raise ValueError('boot banner inside campaign')
        if not line.startswith('SPATIAL_'):
            continue
        rows.append(line)
        numbers.append(line_no)
        if len(rows) == count:
            snapshots.append(('\n'.join(rows) + '\n', numbers))
            rows, numbers = [], []
    if rows or len(snapshots) != 6:
        raise ValueError('exactly six complete meter groups required')
    return snapshots


def campaign(log, reaction):
    snapshots = groups(log, reaction)
    windows, boundaries = {}, []
    for i, name in enumerate(NAMES):
        pair = snapshots[i][0] + snapshots[i + 1][0]
        a, b = spatial.parse(pair, reaction)
        # Use outage validation for transitions and adverse windows too;
        # independent phase predicates below retain valid negative evidence.
        windows[name] = spatial.interval(pair, reaction, 'outage')
        if not i:
            boundaries.append(a)
        boundaries.append(b)
    boundary_rows = []
    for snapshot, (_, lines) in zip(boundaries, snapshots):
        m, p = snapshot['SPATIAL_METER_V1'], snapshot['SPATIAL_PANEL_V1']
        boundary_rows.append({'lines': lines, 'uptime_us': m['uptime_us'],
                              'online': m['online'], 'enabled': m['enabled'],
                              'contact': p['contact']})
    checks = {
        'all_boundaries_online_enabled_no_contact': all(
            b['online'] == b['enabled'] == 1 and b['contact'] == 0 for b in boundary_rows),
        'all_observation_windows_long_enough': all(
            windows[p]['elapsed_us'] >= MIN_WINDOW_US for p in PHASES),
    }
    for phase in ('before', 'after_rejoin'):
        d = windows[phase]['delta']
        checks[phase + '_remote_rx_and_completed_frame'] = d['rx'] > 0 and d['remote_frames'] > 0
    d = windows['settled_outage']['delta']
    checks['outage_no_accepted_rx_or_completed_remote_frame'] = d['rx'] == d['remote_frames'] == 0
    checks['outage_local_compute_and_completed_frame'] = d['steps'] > 0 and d['local_frames'] > 0
    return {'schema': 1, 'model': 'reaction' if reaction else 'light',
            'observation': 'observed_pattern' if all(checks.values()) else 'not_demonstrated',
            'minimum_observation_window_us': MIN_WINDOW_US,
            'checks': checks, 'boundaries': boundary_rows, 'windows': windows,
            'limits': ('Phase assignments and identities are operator-reported. Counters witness only panel-side '
                       'accepted packets, completed local/remote frames and local steps. Boundary flags do not '
                       'prove continuous configuration or absence of touch. No independent proof of worker '
                       'outage, RF loss, exact rejoin latency, sequence identity, state equivalence or audio. '
                       'Transition windows are descriptive, not latency bounds. Boot detection is limited to '
                       'observed banners and counter/heap invariants; a missing banner is not proof of no reset.')}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--model', choices=('light', 'reaction'), required=True)
    ap.add_argument('--panel-board', required=True)
    ap.add_argument('--panel-sha256', required=True)
    ap.add_argument('--worker-board', required=True)
    ap.add_argument('--worker-sha256', required=True)
    ap.add_argument('--log', type=Path, required=True)
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args()
    try:
        identities = {}
        for role in ('panel', 'worker'):
            board, digest = getattr(args, role + '_board'), getattr(args, role + '_sha256')
            if not board.strip() or not re.fullmatch(r'[0-9a-fA-F]{64}', digest):
                raise ValueError('invalid board or firmware digest: ' + role)
            identities[role] = {'board': board, 'firmware_sha256': digest.lower()}
        if args.log.resolve() == args.out.resolve():
            raise ValueError('output must not overwrite input')
        raw = args.log.read_bytes()
        result = campaign(raw.decode('utf-8'), args.model == 'reaction')
        result.update(log_sha256=hashlib.sha256(raw).hexdigest(), identities_operator_reported=identities)
        with args.out.open('x', encoding='utf-8') as f:
            json.dump(result, f, indent=2, allow_nan=False)
            f.write('\n')
        return 0 if result['observation'] == 'observed_pattern' else 2
    except (OSError, ValueError, UnicodeError) as exc:
        ap.error(str(exc))


if __name__ == '__main__':
    raise SystemExit(main())
