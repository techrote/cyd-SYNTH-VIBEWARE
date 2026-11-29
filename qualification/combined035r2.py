"""QA035 independent combined Windows entrypoint execution. Pins historical source and exact ZIP."""
import base64, hashlib, io, json, os, pathlib, subprocess, sys, urllib.request, zipfile
from pathlib import Path
API='https://api.github.com/repos/techrote/cyd-SYNTH-VIBEWARE'
H='2a5985efd6e4cb00d6e59fe65787158b9939cd5d'
T='e6e6dbff698df7b57145badf4454bae64089c750'
EXPECTED='5f833b26ec6c5bd8d661098ec9f4f189e999ee933f49f4fb9e79fb9f0d28b9a8'
def need(ok,why):
    if not ok: raise ValueError(why)
def sha(b): return hashlib.sha256(b).hexdigest()
def get(path):
    r=urllib.request.Request(API+path,headers={'Accept':'application/vnd.github+json','User-Agent':'QA035'})
    r.add_unredirected_header('Authorization','Bearer '+os.environ['GH_TOKEN'])
    with urllib.request.urlopen(r,timeout=180) as f: return f.read()
def blob(s):
    b=base64.b64decode(json.loads(get('/git/blobs/'+s))['content'])
    need(hashlib.sha1(b'blob %d\0'%len(b)+b).hexdigest()==s,'blob identity'); return b
def load(b):
    with zipfile.ZipFile(io.BytesIO(b)) as z:
        need(z.testzip() is None and len(z.namelist())==len(set(z.namelist())),'ZIP CRC/inventory')
        return {i.filename:z.read(i) for i in z.infolist() if not i.is_dir()}
def main():
    need(os.name=='nt','actual Windows required')
    work=Path('QA035 spaced work').resolve(); work.mkdir()
    assembler=work/'collection.py'; assembler.write_bytes(blob('50b7ab4e375165ca31457f51eb42fb4e73f1119f').replace(b'info.compress_type = ZIP_DEFLATED', b'info.create_system = 3; info.compress_type = ZIP_DEFLATED'))
    pins=work/'pins.json'; pins.write_bytes(blob('102fc7da3b7cb6006736e89dc5074e2d8d623fe6'))
    cfg=json.loads(pins.read_bytes()); need((cfg['head'],cfg['tree'])==(H,T),'frozen source identity')
    for p in cfg['apps']+[cfg['board']]:
        b=get('/actions/artifacts/'+str(p['artifact'])+'/zip'); need(sha(b)==p['sha256'],'outer pin'); (work/('github-actions-artifact-%s.zip'%p['artifact'])).write_bytes(b)
    import zlib
    print('ZIP toolchain',sys.version,zlib.ZLIB_RUNTIME_VERSION,flush=True)
    archive=work/'frozen.zip'
    subprocess.run([sys.executable,'-O',str(assembler),str(pins),str(work),str(archive)],check=True,timeout=180)
    data=archive.read_bytes(); need(sha(data)==EXPECTED,'frozen combined ZIP digest')
    f=load(data); need(len(f)==328,'file inventory')
    checks={}
    for l in f['SHA256SUMS.txt'].decode().splitlines():
        d,n=l.split('  ',1); need(n not in checks and n in f and sha(f[n])==d,'manifest '+n); checks[n]=d
    need(len(checks)==327 and set(checks)==set(f)-{'SHA256SUMS.txt'},'manifest coverage')
    receipt=json.loads(f['COLLECTION.json']); need((receipt['head'],receipt['tree'],receipt['physical'])==(H,T,'HOLD'),'collection identity')
    selectors=[x for x in f['START.txt'].decode().splitlines() if x.lower().endswith('.exe')]
    need(selectors==[p['name']+'/'+p['exe'] for p in cfg['apps']] and len(selectors)==8,'START selectors')
    total=0
    for p in receipt['apps']:
        outer=load((work/('github-actions-artifact-%s.zip'%p['artifact'])).read_bytes())
        inner=outer[p['zip']]; need(sha(inner)==p['inner_sha256'],'inner pin')
        orig=load(inner); actual={n.split('/',1)[1]:b for n,b in f.items() if n.startswith(p['name']+'/')}
        need(orig==actual,'app equality '+p['name']); total+=len(orig)
        guide='WINDOWS.md' if p['name']=='XENOBIO' else 'README.md'
        need(guide in orig and orig[p['exe']][:2]==b'MZ','guide/entrypoint')
    need(total==277,'original file count')
    root=work/'fresh extracted collection'; root.mkdir()
    for n,b in f.items():
        p=root/n; need(p.resolve().is_relative_to(root),'unsafe extraction'); p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(b); need(p.read_bytes()==b,'extraction')
    print('PASS 327 hashes; 328 extracted files; 277 identical original app files; eight selectors and guides',flush=True)
    env=dict(os.environ); system=Path(os.environ['SystemRoot']); env['PATH']=str(system/'System32')+';'+str(system)
    for key in ('SDL_VIDEODRIVER','SDL_AUDIODRIVER','GH_TOKEN'): env.pop(key,None)
    for entry in selectors:
        exe=root/entry
        r=subprocess.run([str(exe),'--smoke'],cwd=exe.parent,env=env,capture_output=True,text=True,timeout=90)
        print(entry,r.stdout,r.stderr,flush=True); need(r.returncode==0,'entrypoint failed '+entry)
    print('PASS all eight combined Windows entrypoint smokes. Physical HOLD.',flush=True)
if __name__=='__main__': main()
