#!/usr/bin/env python3
"""Apply the already admitted PLATFORM127 batch to the exact original stage."""
import base64, gzip, hashlib, json, pathlib, subprocess, sys

def blob(b):
    return hashlib.sha1(f'blob {len(b)}\0'.encode() + b).hexdigest()

def require(ok, msg):
    if not ok:
        raise ValueError(msg)

old_pins={4:'ddd2dad416180d15431e82bc95df327f7c9bc807',8:'24ec8f58d6599644acb1babfeeacde001aa6c770'}
new_pins={4:'8759a002d157c078e33966cb7f70ccd48a00c69f',8:'073fce74b633141e74de134b4ebce4939392ba1c'}
changed={'main/'+x for x in ('cooperative.hpp','running_window.hpp','staged_window.inc','ready_owner.inc')}
def files(root):
    return {p.relative_to(root).as_posix():blob(p.read_bytes()) for p in root.rglob('*') if p.is_file() and p!=root/'manifest.json'}
def apply(transport, stage):
    encoded=(transport/'combined.patch.gz.b64').read_bytes()
    require(blob(encoded)=='9c858a5d6bea1bb3fd2508ed703aef69f036b98c','transport patch pin mismatch')
    patch=gzip.decompress(base64.b64decode(encoded,validate=True))
    require(blob(patch)=='53adedc708b13e672bafa50ec35641977bc0c137','decoded patch pin mismatch')
    for rows in (4,8):
        root=stage/f'rows{rows}'
        before=(root/'manifest.json').read_bytes(); after=(transport/f'manifest-{rows}.json').read_bytes()
        require(blob(before)==old_pins[rows] and blob(after)==new_pins[rows],f'rows{rows}: manifest pin mismatch')
        a,b=json.loads(before)['files'],json.loads(after)['files']
        require(len(a)==len(b)==19 and a.keys()==b.keys() and {k for k in a if a[k]!=b[k]}==changed,'wrong change set')
        require(files(root)==a,'original stage mismatch')
        subprocess.run(['git','apply','--check','-'],cwd=root/'main',input=patch,check=True)
        subprocess.run(['git','apply','-'],cwd=root/'main',input=patch,check=True)
        require(files(root)==b,'successor stage mismatch')
        (root/'manifest.json').write_bytes(after)
        print(f'rows={rows}: 19 exact successor files; 4 changed; manifest {new_pins[rows]}')
if __name__=='__main__':
    apply(pathlib.Path(sys.argv[1]),pathlib.Path(sys.argv[2]))
