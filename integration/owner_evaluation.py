"""Attach independent QA018 receipts to the frozen six-instrument preview."""
import argparse
import hashlib
import io
import json
import re
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

HEAD = '260098ea439ccd0f34fef26d454e89f31de0720e'
TREE = '2274b606cfd0e6cf8c503adeeff681e8eaed6602'
PREVIEW = '9970ac841b2019b2dfc8f7b6a175b93d7126fa04995a5fe862e04c0c7b2af117'
QA = '2b9895102f6cb78223634e9b6d5e65dd272a1f9a2a67d18ecc06fe4d7201a8fb'
RUN = 'https://github.com/techrote/cyd-SYNTH-VIBEWARE/actions/runs/46183664182'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def need(ok, message):
    if not ok:
        raise ValueError(message)


def pinned(raw, digest):
    need(sha(raw) == digest, 'input digest mismatch')
    with ZipFile(io.BytesIO(raw)) as z:
        need(z.testzip() is None, 'ZIP CRC failure')
        return {n: z.read(n) for n in z.namelist() if not n.endswith('/')}


def verify(files, manifest):
    seen = set()
    for line in files[manifest].decode('ascii').splitlines():
        digest, name = line.split('  ', 1)
        need(name not in seen and name in files and sha(files[name]) == digest, 'manifest: ' + name)
        seen.add(name)
    need(seen == set(files) - {manifest}, 'manifest coverage')
    return len(seen)


def assemble(preview, qa, output):
    files = pinned(preview, PREVIEW)
    need(verify(files, 'SHA256SUMS.txt') == 218, 'preview coverage')
    original = json.loads(files['COLLECTION.json'])
    need((original['head'], original['tree'], original['physical']) == (HEAD, TREE, 'HOLD'), 'preview identity')
    evidence = pinned(qa, QA)
    profiles = original['board']['profiles']
    status = dict(line.split('\t') for line in evidence['profile-status.tsv'].decode().splitlines())
    need(status == dict.fromkeys(profiles, 'PASS'), 'profile status')
    need(not any(n.lower().endswith(('.bin', '.elf', '.hex', '.uf2', '.img')) for n in evidence), 'firmware payload')
    count, resources = 0, {}
    for profile in profiles:
        group = {n[len(profile)+1:]: b for n,b in evidence.items() if n.startswith(profile + '/')}
        count += verify(group, 'manifest.sha256')
        need(group['source-commit.txt'].decode().strip() == HEAD and group['source-tree.txt'].decode().strip() == TREE, 'QA source identity')
        author = json.loads(files['board-evidence/' + profile + '/receipt.json'])['sizes']
        sizes = {}
        for key in ('RAM', 'Flash'):
            match = re.search(r'^' + key + r':.*\(used (\d+) bytes from (\d+) bytes\)', group['build.txt'].decode(), re.M)
            need(match, 'missing size: ' + profile)
            used, capacity = map(int, match.groups())
            need(0 < used <= capacity, 'invalid size: ' + profile)
            sizes[key.lower()] = {'used': used, 'capacity': capacity}
        resources[profile] = {'author': author, 'independent': sizes}
    need(count == 56, 'QA manifest coverage')
    receipt = dict(head=HEAD, tree=TREE, physical='HOLD', preview_sha256=PREVIEW,
                   qa_head='8f9ee70c2ebb931b82a911b3b6831f27c6c5d25c', qa_run=46183664182,
                   windows_job=141098640925, target_job=141098641194, target_artifact=15278911986,
                   target_sha256=QA, target_payload_checks=count, extracted_apps=6,
                   exact_regenerated_media=93, resources=resources,
                   qualification='Independent Windows extracted replay and target compile/link PASS; owner evaluation pending; no physical or merge authorization')
    files['OWNER-EVALUATION.json'] = (json.dumps(receipt, indent=2, sort_keys=True) + '\n').encode()
    files['qa018-board-evidence.zip'] = qa
    files['START.txt'] = ('OWNER EVALUATION - Draft/HOLD\nIndependent QA018: six extracted Windows graphical replays, 93 exact regenerated media files, clean Windows rebuilds, seven CYD compile/link profiles PASS.\n'
                          + RUN + '\nExtract once and launch one standalone app at a time:\n'
                          + '\n'.join(p['name'] + '/' + p['exe'] for p in original['apps'])
                          + '\nRead each application guide. COLLECTION.json is the original author-preview receipt; OWNER-EVALUATION.json records subsequent QA evidence.\nNo physical execution, installable firmware, release or merge authorization.\n').encode()
    del files['SHA256SUMS.txt']
    files['SHA256SUMS.txt'] = ''.join(f'{sha(b)}  {n}\n' for n,b in sorted(files.items())).encode()
    with ZipFile(output, 'x', compression=ZIP_DEFLATED, compresslevel=6) as z:
        for n,b in sorted(files.items()):
            info = ZipInfo(n, (2026, 1, 1, 0, 0, 0))
            info.compress_type = ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            z.writestr(info, b)
    with ZipFile(output) as z:
        need(z.testzip() is None, 'output ZIP CRC')
        total = verify({n:z.read(n) for n in z.namelist()}, 'SHA256SUMS.txt')
    print(f'PASS {count} independent checks, {total} combined checks; {sha(output.read_bytes())}')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for name in ('preview', 'qa', 'output'):
        p.add_argument(name, type=Path)
    a = p.parse_args()
    assemble(a.preview.read_bytes(), a.qa.read_bytes(), a.output)
