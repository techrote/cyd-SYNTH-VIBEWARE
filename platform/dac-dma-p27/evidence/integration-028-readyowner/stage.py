#!/usr/bin/env python3
"""Materialize the two exact stage manifests from pinned local Git-blob bytes.
Does not admit or reconstruct the original PLATFORM118 ZIP, build or activate firmware.
"""
import argparse, base64, hashlib, io, json, pathlib, re, tarfile, tempfile, os

OVERLAY_SHA256 = 'c4488ce5b983b0a4fe7954c539c4a3a05af6405dfca79b65a2704dee1fcfe2d6'
MANIFESTS = {4:'a4cd24319214695f115ab0ddcbf3322b9eafebcbf22e25646d649764c42ec7e5', 8:'5dc383b84ca60cc980a6d2961c1169df8a812a6f1e7a3496a79486d8413c1135'}
BASE = 'c2640e0c290a3411c6be1460f0cdfcbb6c6c2009'

def digest(b): return hashlib.sha256(b).hexdigest()
def blob(b): return hashlib.sha1(f'blob {len(b)}\0'.encode()+b).hexdigest()
def require(ok, msg):
    if not ok: raise ValueError(msg)
def read_overlay(encoded, expected):
    compressed = base64.b64decode(encoded, validate=True)
    require(digest(compressed)==expected, 'overlay digest mismatch')
    found={}
    with tarfile.open(fileobj=io.BytesIO(compressed), mode='r:xz') as tar:
        for member in tar:
            if member.isdir(): continue
            require(member.isfile(), 'nonregular overlay member')
            require(0 <= member.size <= 4_000_000, 'overlay member too large')
            with tar.extractfile(member) as f: data=f.read()
            require(len(data)==member.size, 'truncated overlay member')
            found[blob(data)]=data
    return found

def materialize(source, dest, manifest_digests=MANIFESTS, overlay_digest=OVERLAY_SHA256):
    source=pathlib.Path(source); dest=pathlib.Path(dest)
    require(not dest.exists() and not dest.is_symlink(), 'destination already exists')
    manifest_data={}
    needed=set()
    for rows, expected in manifest_digests.items():
        raw=(source/f'manifest-{rows}.json').read_bytes()
        require(digest(raw)==expected, f'rows{rows} manifest digest mismatch')
        m=json.loads(raw)
        require(m['rows']==rows and m['base']==BASE and len(m['files'])==19, 'manifest contract mismatch')
        for name, sha in m['files'].items():
            p=pathlib.PurePosixPath(name)
            require(not p.is_absolute() and '..' not in p.parts and str(p)==name and '\\' not in name and ':' not in name and name!='.', 'invalid stage path')
            require(re.fullmatch('[0-9a-f]{40}',sha) is not None, 'invalid Git blob pin')
            needed.add(sha)
        manifest_data[rows]=(m,raw)
    recovered=read_overlay((source/'overlay.tar.xz.b64').read_bytes(),overlay_digest)
    data={}; origins={}
    for sha in sorted(needed):
        p=source/'blobs'/sha
        if p.is_file():
            b=p.read_bytes(); require(blob(b)==sha, f'local blob digest mismatch: {sha}'); origins[sha]='direct'
        else:
            require(sha in recovered, f'missing exact blob: {sha}'); b=recovered[sha]; origins[sha]='overlay'
        data[sha]=b
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='readyowner-',dir=dest.parent) as work:
        stage=pathlib.Path(work)/'stage'; stage.mkdir()
        for rows,(m,raw) in manifest_data.items():
            root=stage/f'rows{rows}'; root.mkdir()
            for name,sha in m['files'].items():
                p=root/name; p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(data[sha]); require(blob(p.read_bytes())==sha,'stage readback mismatch')
            (root/'manifest.json').write_bytes(raw)
        (stage/'transport-receipt.json').write_text(json.dumps({'status':'transport-only','base':BASE,'origins':origins,'original_archive_admitted':False,'target_build_run':False},indent=2)+'\n')
        require(not dest.exists() and not dest.is_symlink(),'destination appeared')
        os.rename(stage,dest)
    return origins

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('source',type=pathlib.Path);p.add_argument('destination',type=pathlib.Path);a=p.parse_args()
    o=materialize(a.source,a.destination);print(f'Stage transport PASS: {len(o)} exact unique blobs, {sum(v=="overlay" for v in o.values())} recovered from pinned overlay; original archive admission and target compilation NOT RUN')
