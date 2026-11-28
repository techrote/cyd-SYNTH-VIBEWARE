"""QA020: recover and replay two exact successor desktop packages."""
import argparse, hashlib, io, os, stat, subprocess, tempfile, zipfile
from pathlib import Path

PINS = {
    15280022461: ('PHOSPHOR', 'a4dac5c0141a25f239ea856f9dfd8a75734a9bb51c5fe2252a99f3060c5e3f49', '287e1054f89fc62c01c8645ee051a7de92a57d34', '560b3bc3b1be6857e4330759ab42d0e95e62f23d', ('audio-owner-test.exe','board-test.exe','desktop-test.exe','split-test.exe')),
    15282316061: ('Grimoire', 'b7db615d9469daeb3de8c59eb04e9912b58e0423842215a86b65bd71023cc154', '88322674c1bef2692162d9f48402c6171a0c2c94', '4df2dc22a23fb73aef747f1e2489cd81444d60b0', ('audio-owner-test.exe','panel-test.exe','strip-test.exe','touch-test.exe')),
}
P14 = ('b7ad6410eca359603195634059cb2e9b2cabc4ec','0cc9887b6325cf79b414d5ef026c4c20946bfbf8','platform/dac-lifecycle/clock_sink.hpp')

def need(ok, msg):
    if not ok: raise ValueError(msg)

def sha(raw): return hashlib.sha256(raw).hexdigest()

def members(raw):
    files, seen = {}, set()
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        for entry in z.infolist():
            n = entry.filename.rstrip('/')
            need(n and not any(c in n for c in '\\:\x00') and all(p not in ('','.','..') and not p.endswith((' ','.')) for p in n.split('/')), 'unsafe path '+n)
            need(n.casefold() not in seen and not stat.S_ISLNK(entry.external_attr >> 16), 'duplicate or link '+n)
            seen.add(n.casefold())
            if not entry.is_dir():
                need(Path(n).suffix.lower() not in ('.bin','.elf','.hex','.uf2','.img'), 'firmware '+n)
                files[n] = z.read(entry)
    return files

def verify(raw, pin):
    name,digest,head,tree,tests = pin
    need(sha(raw)==digest, 'outer digest')
    outer = members(raw)
    zips = [n for n in outer if n.endswith('.zip')]
    need(len(zips)==1, 'one inner ZIP')
    inner = outer[zips[0]]
    for n,b in outer.items():
        if n.endswith('.sha256'): need(b.decode().split()[0].lower()==sha(inner),'inner sidecar')
    files = members(inner)
    seen = set()
    for line in files['SHA256SUMS.txt'].decode('utf-8-sig').splitlines():
        h,n = line.split(maxsplit=1)
        n = n.lstrip('*').removeprefix('./').replace('\\','/')
        need(n in files and n not in seen and sha(files[n])==h.lower(), 'manifest '+n)
        seen.add(n)
    need(seen==set(files)-{'SHA256SUMS.txt'},'manifest coverage')
    need(files['SOURCE.txt'].decode().splitlines()==[head,tree],'source pin')
    need(tuple(files['P14-SOURCE.txt'].decode().splitlines())==P14,'P14 pin')
    b = files['clock_sink.hpp']
    need(hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()==P14[1],'P14 raw blob')
    exes = {name+'.exe','replay.exe',*tests}
    need({n for n in files if n.lower().endswith('.exe')}==exes and all(files[n][:2]==b'MZ' for n in exes),'executable inventory')
    return files, sha(inner), len(seen)

def execute(root, files, pin):
    need(os.name=='nt','actual Windows required')
    name,_,_,_,tests = pin
    env = {k:v for k,v in os.environ.items() if k.upper() not in ('GH_TOKEN','GITHUB_TOKEN','GH_ENTERPRISE_TOKEN','GITHUB_ENTERPRISE_TOKEN','PATH')}
    system = os.environ['SystemRoot']; env['PATH']=system+'\\System32;'+system
    def run(exe,*args): subprocess.run([str(root/exe),*map(str,args)],cwd=root,env=env,check=True,timeout=180)
    media = root/'QA reproduced media'; media.mkdir()
    run('replay.exe',media)
    for exe in tests: run(exe)
    expected = {n[6:]:b for n,b in files.items() if n.startswith('media/') and n.endswith(('.wav','.ppm'))}
    actual = {p.name:p.read_bytes() for p in media.iterdir() if p.suffix in ('.wav','.ppm')}
    need(expected and actual==expected,'exact media mismatch')
    run(name+'.exe','--smoke')
    print(name,'PASS actual extracted Windows replay, exact media',len(expected),flush=True)

def main():
    p=argparse.ArgumentParser(); p.add_argument('--local',type=Path); p.add_argument('--execute',action='store_true'); a=p.parse_args()
    with tempfile.TemporaryDirectory(prefix='QA020 extracted ') as tmp:
        for aid,pin in PINS.items():
            raw=(a.local/f'qa020-{aid}.zip').read_bytes() if a.local else subprocess.check_output(['gh','api',f'repos/techrote/cyd-SYNTH-VIBEWARE/actions/artifacts/{aid}/zip'],timeout=180)
            files,inner,count=verify(raw,pin)
            root=Path(tmp)/pin[0]/'owner audition'; root.mkdir(parents=True)
            for n,b in files.items():
                f=root/n; f.parent.mkdir(parents=True,exist_ok=True); f.write_bytes(b); need(f.read_bytes()==b,'extraction '+n)
            print(pin[0], 'PASS manifest',count,'inner SHA256',inner,flush=True)
            if a.execute: execute(root,files,pin)

if __name__=='__main__': main()
