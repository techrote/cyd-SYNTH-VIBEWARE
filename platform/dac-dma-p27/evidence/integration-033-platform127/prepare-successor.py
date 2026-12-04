#!/usr/bin/env python3
"""Stage only the exact PLATFORM123–126 donor batch, never activate hardware."""
import hashlib,json,subprocess,sys,tempfile,zipfile,shutil
from pathlib import Path
ROOT=Path(__file__).resolve().parent
ARCHIVE=ROOT/'cyd-platform126-isolated-generation.zip'
PARENT_SHA='7cc43e4568f433a18f53c1aa2414b36bd67cf3d01cf15b610ca18f5860fb88a3'
BASE_MANIFEST={4:'ddd2dad416180d15431e82bc95df327f7c9bc807',8:'24ec8f58d6599644acb1babfeeacde001aa6c770'}
FINAL={'cooperative.hpp':'7b82d23364efbdd6c3fc8e9d0f01fef481b22dd8','running_window.hpp':'fd74512ac0b6fb4bbf9e91c10a2cdb26f23d72ca','staged_window.inc':'bb53deb5e76fe39dd3b490018fadbefa04ebb501','ready_owner.inc':'3fb47a156d727454b3e1527bced26761b24107e4'}
def blob(p):
    b=p.read_bytes();return hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()
def require(ok,msg):
    if not ok:raise SystemExit(msg)
def unpack(p,d):
    with zipfile.ZipFile(p) as z:z.extractall(d)
def run(*args,cwd=None):subprocess.run(args,cwd=cwd,check=True)
def files(d):return {str(p.relative_to(d)):blob(p) for p in sorted(d.rglob('*')) if p.is_file() and p!=d/'profile-manifest.json'}
def main():
    require(len(sys.argv)==2,'usage: prepare-successor.py FRESH_DIRECTORY')
    out=Path(sys.argv[1]).resolve();require(not out.exists() and not out.is_relative_to(ROOT),'fresh external output required')
    require(hashlib.sha256(ARCHIVE.read_bytes()).hexdigest()==PARENT_SHA,'wrong predecessor archive')
    with tempfile.TemporaryDirectory() as tmp:
        w=Path(tmp);p126=w/'126';p125=w/'125';p124=w/'124';orig=w/'original'
        unpack(ARCHIVE,p126);run('sha256sum','-c','SHA256SUMS',cwd=p126)
        unpack(p126/'cyd-platform125-isolated-pending-strip.zip',p125);run('sha256sum','-c','SHA256SUMS',cwd=p125)
        unpack(p125/'cyd-platform124-frame-cadence.zip',p124);run('sha256sum','-c','SOURCE-SHA256SUMS',cwd=p124)
        unpack(p124/'cyd-platform118-ready-owner-link-profile.zip',orig);run('sha256sum','-c','LINK-SHA256SUMS',cwd=orig)
        patches=[p124/'urgent-touch.patch',p124/'reserve.patch',p124/'cadence.patch',p125/'pending.patch',p126/'generation.patch']
        for rows in (4,8):
            base=w/f'base{rows}';stage=w/f'stage{rows}'
            run(sys.executable,str(orig/'link-profile/prepare.py'),str(rows),str(base))
            manifest=base/'profile-manifest.json';require(blob(manifest)==BASE_MANIFEST[rows],'original stage manifest pin mismatch')
            meta=json.loads(manifest.read_text());before=files(base);require(before==meta['files'],'original stage content mismatch')
            shutil.copytree(base,stage)
            for patch in patches:
                with patch.open('rb') as f:subprocess.run(['patch','--batch','--forward','-p1'],cwd=stage/'main',stdin=f,check=True)
            after=files(stage);expected={**before,**{'main/'+k:v for k,v in FINAL.items()}}
            require(after==expected,'unexpected successor stage content')
            meta.update(files=after,original_manifest=BASE_MANIFEST[rows],donor='PLATFORM123-126 / independent batch admission pending',patch_blobs=[blob(p) for p in patches])
            (stage/'profile-manifest.json').write_text(json.dumps(meta,indent=2,sort_keys=True)+'\n')
            print(f'rows={rows} original={BASE_MANIFEST[rows]} successor={blob(stage/"profile-manifest.json")} exact_files={len(after)} changed=4',flush=True)
        out.mkdir(parents=True)
        for rows in (4,8):
            for kind in ('base','stage'):shutil.copytree(w/f'{kind}{rows}',out/f'{kind}{rows}')
        shutil.copytree(orig/'mock',out/'mock')
        shutil.copyfile(orig/'link-profile/link_smoke.cpp',out/'link_smoke.cpp')
        s=(orig/'ready_owner_test.cpp').read_text();needle='#include "ready_owner.inc"\n';require(s.count(needle)==1,'fixture include mismatch')
        (out/'ready_owner_test.cpp').write_text(s.replace(needle,''))
        shutil.copyfile(p124/'cadence_test.cpp',out/'cadence_test.cpp')
        with (ROOT/'forward.patch').open('rb') as f:subprocess.run(['patch','--batch','--forward','-p1'],cwd=out,stdin=f,check=True)
if __name__=='__main__':main()
