"""Offline analysis of M18 CHECKPOINT_*_V1 serial meter pairs; no device I/O."""
import argparse
import hashlib
import json
import re
from pathlib import Path

METER = ('uptime_us work_us work_max_us net_us net_max_us export_us export_max_us '
         'render_us render_max_us tx rx rejected tx_fail heap min_heap largest online enabled').split()
PANEL = 'bytes local_seq remote_seq saved target admitted refused caught_up cold slices frames contact'.split()
WORKER = 'bytes seq starts complete aborted pending'.split()
DIGITAL = ('ticks skipped nonmid digest blocks faults expired max_gap_us service_us service_max_us '
           'queued armed palette colour focus_x focus_y').split()
ARMS = ('radio-off', 'radio-local', 's3', 'c3', 'outage')


def row(line, tag, keys):
    parts = line.split()
    if len(parts) != len(keys) + 1 or parts[0] != tag:
        raise ValueError('invalid ' + tag)
    result = {}
    for key, token in zip(keys, parts[1:]):
        if key == 'digest':
            if not re.fullmatch(r'digest=[0-9a-fA-F]{8}', token):
                raise ValueError('invalid digest')
            result[key] = token.split('=')[1].lower()
            continue
        if not re.fullmatch(key + r'=[0-9]{1,20}', token):
            raise ValueError('invalid ' + key)
        value = int(token.split('=')[1])
        wide = key == 'uptime_us' or key in ('work_us', 'net_us', 'export_us', 'render_us', 'ticks', 'skipped', 'nonmid', 'service_us')
        if value >= 2**(64 if wide else 32):
            raise ValueError('overflow ' + key)
        result[key] = value
    return result


def parse(log, role, digital=False):
    if role not in ('panel', 'worker') or (digital and role != 'panel'):
        raise ValueError('unknown role or digital worker')
    tag, keys = ('CHECKPOINT_PANEL_V1', PANEL) if role == 'panel' else ('CHECKPOINT_WORKER_V1', WORKER)
    schema = [('CHECKPOINT_METER_V1', METER), (tag, keys)]
    if digital:
        schema.append(('CHECKPOINT_DIGITAL_V1', DIGITAL))
    samples, pending = [], []
    for raw in log.splitlines():
        line = raw.strip()
        if line.startswith(('M18 checkpoint visual-only', 'M28 checkpoint DIGITAL ONLY')) and (samples or pending):
            raise ValueError('boot inside capture')
        if not line.startswith('CHECKPOINT_'):
            continue
        pending.append(row(line, *schema[len(pending)]))
        if len(pending) == len(schema):
            samples.append(tuple(pending))
            pending = []
    if pending or len(samples) != 2:
        raise ValueError('exactly two complete meter groups required')
    return samples


def digital_metrics(a, b, elapsed):
    counters = ('ticks', 'skipped', 'nonmid', 'blocks', 'faults', 'expired', 'service_us')
    maxima = ('max_gap_us', 'service_max_us')
    for state in (a, b):
        if (state['nonmid'] > state['ticks'] or state['queued'] > 256 or
                state['armed'] not in (0, 1) or state['palette'] > 3 or state['colour'] > 3 or
                state['focus_x'] > 256 or state['focus_y'] > 256 or
                state['service_max_us'] > state['service_us']):
            raise ValueError('invalid digital snapshot')
    if any(b[k] < a[k] for k in counters + maxima):
        raise ValueError('digital counter reset or wrap')
    d = {k: b[k] - a[k] for k in counters}
    if d['nonmid'] > d['ticks'] or not d['ticks'] + d['skipped']:
        raise ValueError('invalid digital interval')
    total = d['ticks'] + d['skipped']
    return {'delta': d, 'logical_due_samples': total,
            'logical_due_per_s': total * 1e6 / elapsed,
            'logical_skipped_fraction': d['skipped'] / total,
            'nonmid_fraction_of_consumed': d['nonmid'] / d['ticks'] if d['ticks'] else None,
            'service_work_fraction': d['service_us'] / elapsed,
            'lifetime_max_us': {k: b[k] for k in maxima},
            'start_state': a, 'end_state': b,
            'limits': 'Cooperative logical clock, includes muted intervals. Boundary arm state is not a continuous arm witness; digest is lifetime, not an interval checksum. Meter timestamps precede digital rows; rates are approximate. Not DAC deadlines, acoustic output or hardware underruns.'}


def window(log, role, arm, digital=False):
    if arm not in ARMS or (role == 'worker' and arm in ('radio-off', 'radio-local')):
        raise ValueError('invalid role/arm')
    first, last = parse(log, role, digital)
    a, p = first[:2]
    b, q = last[:2]

    def delta(x, y, k):
        if y[k] < x[k]:
            raise ValueError('counter reset or wrap: ' + k)
        return y[k] - x[k]

    elapsed = delta(a, b, 'uptime_us')
    if not elapsed or not p['bytes'] or p['bytes'] != q['bytes']:
        raise ValueError('invalid duration or object footprint')
    for m, s in ((a, p), (b, q)):
        flag = 'contact' if role == 'panel' else 'pending'
        if any(v not in (0, 1) for v in (m['online'], m['enabled'], s[flag])):
            raise ValueError('invalid flag')
        if m['min_heap'] > m['heap'] or m['largest'] > m['heap']:
            raise ValueError('invalid heap snapshot')
        if role == 'worker' and s['starts'] != s['complete'] + s['aborted'] + s['pending']:
            raise ValueError('worker transfer accounting mismatch')
        if role == 'panel' and not digital and arm != 'outage' and s['contact']:
            raise ValueError('touch active at steady boundary')
    if b['min_heap'] > a['min_heap']:
        raise ValueError('lifetime heap minimum increased')
    work = ('work_us', 'net_us', 'export_us', 'render_us')
    maxima = {k.replace('_us', '_max_us'): b[k.replace('_us', '_max_us')] for k in work}
    for k in maxima:
        delta(a, b, k)
    d = {k: delta(a, b, k) for k in (*work, 'tx', 'rx', 'rejected', 'tx_fail')}
    counters = ('admitted', 'refused', 'caught_up', 'cold', 'slices', 'frames') if role == 'panel' else ('seq', 'starts', 'complete', 'aborted')
    d.update({k: delta(p, q, k) for k in counters})
    if role == 'panel' and any(d[k] for k in ('tx', 'tx_fail', 'export_us')):
        raise ValueError('panel transmitted or exported')
    if role == 'worker' and any(d[k] for k in ('rx', 'rejected', 'render_us')):
        raise ValueError('worker received or rendered')
    if arm in ('radio-off', 'radio-local'):
        if any(m['online'] != int(arm == 'radio-local') or m['enabled'] for m in (a, b)) or d['rx'] or d['admitted']:
            raise ValueError('local arm contradicts counters/flags')
        if arm == 'radio-off' and (d['net_us'] or d['rejected']):
            raise ValueError('radio-off arm performed socket work')
    if arm in ('s3', 'c3'):
        if any(not m['online'] or not m['enabled'] for m in (a, b)) or not d['rx' if role == 'panel' else 'tx']:
            raise ValueError('no active remote stream at boundaries')
    packets = d['rx' if role == 'panel' else 'tx']
    # Counters combine 788-byte projections and 1048-byte checkpoint fragments.
    report = {'elapsed_us': elapsed, 'delta': d, 'loop_work_fraction': {k: d[k]/elapsed for k in work},
            'lifetime_max_us': maxima, 'heap_end': {k: b[k] for k in ('heap', 'min_heap', 'largest')},
            'object_bytes': q['bytes'], 'start_state': p, 'end_state': q,
            'start_flags': {k: a[k] for k in ('online', 'enabled')},
            'end_flags': {k: b[k] for k in ('online', 'enabled')},
            'application_bytes_per_s_bounds': [packets*n*1e6/elapsed for n in (788, 1048)],
            'completed_frames_or_ticks_per_s': d['frames' if role == 'panel' else 'seq']*1e6/elapsed}

    if digital:
        report['digital'] = digital_metrics(first[2], last[2], elapsed)
    return report


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--arm', choices=ARMS, required=True)
    ap.add_argument('--digital', action='store_true', help='Require M28 digital panel meter triplets')
    ap.add_argument('--panel', type=Path, required=True)
    ap.add_argument('--panel-board', required=True)
    ap.add_argument('--panel-sha256', required=True)
    ap.add_argument('--worker', type=Path)
    ap.add_argument('--worker-board')
    ap.add_argument('--worker-sha256')
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args()
    try:
        remote = args.arm in ('s3', 'c3', 'outage')
        if remote != bool(args.worker) or remote != bool(args.worker_board) or remote != bool(args.worker_sha256):
            raise ValueError('remote/outage arms require worker log, board and digest; local arms omit them')
        inputs = [('panel', args.panel, args.panel_board, args.panel_sha256)]
        if remote:
            inputs.append(('worker', args.worker, args.worker_board, args.worker_sha256))
        paths = [p.resolve() for _, p, _, _ in inputs] + [args.out.resolve()]
        if len(set(paths)) != len(paths):
            raise ValueError('input/output paths must be distinct')
        report = {'schema': 2 if args.digital else 1, 'arm_operator_reported': args.arm, 'endpoints': {},
                  'limits': 'Operator-reported identities and arm; independent unsynchronized windows. No paired loss, RTT, exact byte rate, RF goodput, interval maxima, exact state equivalence, audio or speedup inferred. Work includes control overhead; outage label does not prove failure/rejoin.'}
        for role, path, board, digest in inputs:
            if not board.strip() or not re.fullmatch(r'[0-9a-fA-F]{64}', digest):
                raise ValueError('invalid board or firmware digest')
            data = path.read_bytes()
            result = window(data.decode('utf-8'), role, args.arm, args.digital and role == 'panel')
            result.update(board_operator_reported=board, firmware_sha256_operator_reported=digest.lower(), log_sha256=hashlib.sha256(data).hexdigest())
            report['endpoints'][role] = result
        with args.out.open('x', encoding='utf-8') as f:
            json.dump(report, f, indent=2, allow_nan=False)
            f.write('\n')
    except (OSError, ValueError, UnicodeError) as exc:
        ap.error(str(exc))


if __name__ == '__main__':
    main()
