"""Offline matched interactive benchmark campaign; no device or serial access."""
import argparse
import hashlib
import json
from pathlib import Path

from bench_capture import parse


def sha(data):
    return hashlib.sha256(data).hexdigest()


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(value):
    require(isinstance(value, str) and len(value) == 64 and
            all(c in '0123456789abcdef' for c in value), 'invalid SHA-256')
    return value


def name(value):
    require(isinstance(value, str) and bool(value.strip()), 'missing identity')
    return value


def keys(obj, expected):
    require(isinstance(obj, dict) and set(obj) == set(expected.split()),
            'unexpected or missing manifest fields')


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"duplicate manifest key: {key!r}")
        result[key] = value
    return result


def read_campaign(path):
    raw = path.read_bytes()
    manifest = json.loads(raw.decode('utf-8'), object_pairs_hook=unique_object)
    keys(manifest, 'schema board firmware_sha256 arms')
    require(type(manifest['schema']) is int and manifest['schema'] == 1, 'manifest schema')
    name(manifest['board'])
    digest(manifest['firmware_sha256'])
    require(isinstance(manifest['arms'], list) and manifest['arms'], 'no arms')
    runs, labels, hashes = [], set(), set()
    for arm in manifest['arms']:
        keys(arm, 'label log audio topology workers outage_slot')
        label = name(arm['label'])
        require(label not in labels, 'duplicate arm label')
        labels.add(label)
        mode = arm['topology']
        require(mode in ('radio-off', 'radio-local', 'offload', 'outage'), 'topology')
        require(arm['audio'] in ('visual', 'audio'), 'audio mode')
        workers = arm['workers']
        require(isinstance(workers, list) and len(workers) <= 2, 'worker list')
        for worker in workers:
            keys(worker, 'kind board firmware_sha256')
            require(worker['kind'] in ('s3', 'c3', 'cyd'), 'worker kind')
            name(worker['board'])
            digest(worker['firmware_sha256'])
        require((len(workers) == 0) == (mode == 'radio-off'), 'topology/worker mismatch')
        slot = arm['outage_slot']
        require((type(slot) is int and 0 <= slot < len(workers)) if mode == 'outage'
                else slot is None, 'outage slot')
        data = (path.parent / name(arm['log'])).read_bytes()
        identity = sha(data)
        require(identity not in hashes, 'duplicate raw capture')
        hashes.add(identity)
        parsed = parse(data.decode('utf-8'))
        require(len(parsed) == 1, 'one benchmark run per log required')
        run = parsed[0]
        h = run['header']
        require(h['nodes'] == len(workers) and h['remote'] == int(mode in ('offload', 'outage'))
                and h['audio'] == int(arm['audio'] == 'audio'), 'manifest/header mismatch')
        runs.append({'arm': arm, 'raw_sha256': identity, 'benchmark': run})
    return manifest, sha(raw), runs


def compare_campaign(runs):
    comparisons = []
    for entry in runs:
        arm, run = entry['arm'], entry['benchmark']
        refs = [r for r in runs if r['arm']['audio'] == arm['audio'] and
                r['arm']['topology'] == 'radio-off' and r['benchmark']['complete']]
        digest_match = run['complete'] and bool(refs) and all(
            [s['grid'] for s in run['samples']] == [s['grid'] for s in r['benchmark']['samples']]
            for r in refs)
        row = {'label': arm['label'], 'complete_digest_agreement': digest_match,
               'radio_off_references': [r['arm']['label'] for r in refs], 'comparisons': []}
        # Radio-on local controls isolate configured-radio cost; clean offload
        # is a separate comparison for the operator-labelled outage arm.
        controls = [r for r in runs if r['arm']['audio'] == arm['audio'] and
                    r['arm']['workers'] == arm['workers'] and r['benchmark']['complete'] and
                    ((arm['topology'] in ('offload', 'outage') and r['arm']['topology'] == 'radio-local') or
                     (arm['topology'] == 'outage' and r['arm']['topology'] == 'offload'))]
        if digest_match:
            for ref in refs + controls:
                b = ref['benchmark']
                if [s['grid'] for s in run['samples']] != [s['grid'] for s in b['samples']]:
                    continue
                row['comparisons'].append({'reference': ref['arm']['label'],
                    'reference_over_arm_batch_latency': {p: b['batch_us'][p] / t if t else None
                        for p, t in run['batch_us'].items()},
                    'reference_over_arm_window_duration': b['end']['elapsed_us'] / run['end']['elapsed_us'],
                    'frame_rate_delta_hz': run['frame_rate_hz'] - b['frame_rate_hz'],
                    'audio_error_delta': run['end']['audio_errors'] - b['end']['audio_errors'],
                    'sampled_min_heap_delta_bytes': run['end']['heap_min_sample'] - b['end']['heap_min_sample']})
        comparisons.append(row)
    return comparisons


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('manifest', type=Path)
    p.add_argument('--out', required=True, type=Path)
    args = p.parse_args(argv)
    try:
        manifest, identity, runs = read_campaign(args.manifest)
        comparisons = compare_campaign(runs)
        result = {'schema': 1, 'manifest_sha256': identity, 'board': manifest['board'],
                  'firmware_sha256': manifest['firmware_sha256'], 'runs': runs, 'comparison': comparisons,
                  'limitations': 'Operator-declared board/firmware/topology/outage; not attested. Buffered rows do not locate outage/rejoin time. Digest agreement is not full-grid verification; audio writes/errors are not DMA underruns.'}
        with args.out.open('x', encoding='utf-8') as f:
            json.dump(result, f, indent=2, allow_nan=False)
            f.write('\n')
        return 0 if all(r['complete_digest_agreement'] for r in comparisons) else 2
    except (OSError, ValueError, KeyError, TypeError) as exc:
        print(f'capture rejected: {exc}')
        return 2


if __name__ == '__main__':
    raise SystemExit(main())
