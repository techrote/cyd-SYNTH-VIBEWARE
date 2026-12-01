"""Read-only gate for a proposed HYBRID072 overlay; never stages or merges files."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import zipfile


def require(ok, message):
    if not ok:
        raise ValueError(message)


def blob(raw):
    return hashlib.sha1(f'blob {len(raw)}\0'.encode() + raw).hexdigest()


def verify_archive(m, path):
    require(path.stat().st_size <= 1024 * 1024, 'archive too large')
    require(hashlib.sha256(path.read_bytes()).hexdigest() == m['archive_sha256'], 'archive digest mismatch')
    pins = {p.removeprefix('cluster/'): e['donor'] for p,e in m['entries'].items() if e['archive']}
    with zipfile.ZipFile(path) as z:
        names = z.namelist()
        require(len(names) == len(pins)+1 and set(names) == set(pins)|{'capture-bundle.json'}, 'archive inventory mismatch')
        for name, sha in pins.items():
            require(blob(z.read(name)) == sha, f'archive blob mismatch: {name}')
    return {'archive_blobs': len(pins)}


def git(repo, *args):
    return subprocess.check_output(['git','-C',str(repo),*args])


def tree(repo, ref):
    # Resolve only a commit, not an index or working-tree name.
    commit = git(repo,'rev-parse','--verify','--end-of-options',ref+'^{commit}').decode().strip()
    rows = {}
    for record in git(repo,'ls-tree','-r','-z',commit).split(b'\0'):
        if record:
            meta, path = record.split(b'\t',1)
            mode, kind, sha = meta.decode('ascii').split()
            rows[path.decode('utf-8','surrogateescape')] = (mode,kind,sha)
    return commit,rows


def verify_overlay(m, repo, candidate, group):
    base_ref, base = tree(repo,m['base'])
    require(base_ref == m['base'], 'base commit identity mismatch')
    candidate_ref, actual = tree(repo,candidate)
    require(subprocess.run(['git','-C',str(repo),'merge-base','--is-ancestor',base_ref,candidate_ref]).returncode == 0,'candidate not descended from pinned base')
    expected = dict(base)
    donors = {}
    for path, entry in m['entries'].items():
        before = base.get(path)
        require((before[2] if before else None) == entry['base'], f'base blob mismatch: {path}')
        if before:
            require(before[0] in ('100644','100755') and before[1] == 'blob',f'unsupported base mode: {path}')
        if group != 'both' and group not in entry['groups']:
            continue
        ref = entry['source']
        if ref not in donors:
            donor_ref, donors[ref] = tree(repo,ref)
            require(donor_ref == ref,'donor commit identity mismatch')
        after = donors[ref].get(path)
        require(after is not None and after[2] == entry['donor'],f'donor blob mismatch: {path}')
        require(after[0] in ('100644','100755') and after[1]=='blob',f'unsupported donor mode: {path}')
        if before is not None:
            require(before[0] == after[0], f'mode drift: {path}')
        expected[path] = after
    mismatches = sorted(p for p in set(expected)|set(actual) if expected.get(p)!=actual.get(p))
    require(not mismatches, 'unexpected/missing/altered tree entries: '+', '.join(mismatches[:20]))
    return {'base':base_ref,'candidate':candidate_ref,'group':group,'changed_paths':sum(base.get(p)!=expected.get(p) for p in expected),'tree_entries':len(expected),'scope':'source compatibility only; no independent acceptance'}


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--manifest',type=Path,default=Path(__file__).with_name('overlay_manifest.json'))
    p.add_argument('--archive',type=Path)
    p.add_argument('--repo',type=Path)
    p.add_argument('--candidate')
    p.add_argument('--group',choices=['toolkit','diagnostic','both'],default='both')
    args=p.parse_args()
    if bool(args.repo)!=bool(args.candidate) or not (args.archive or args.repo):
        p.error('provide --archive and/or both --repo and --candidate')
    try:
        m=json.loads(args.manifest.read_text(encoding='utf-8'))
        out={}
        if args.archive: out.update(verify_archive(m,args.archive))
        if args.repo: out.update(verify_overlay(m,args.repo,args.candidate,args.group))
        print(json.dumps(out,sort_keys=True))
    except (ValueError,OSError,subprocess.CalledProcessError,zipfile.BadZipFile,KeyError) as exc:
        p.exit(2,f'REFUSED: {exc}\n')


if __name__=='__main__':
    main()
