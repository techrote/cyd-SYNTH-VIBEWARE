"""Independent frozen eight-app custody, Windows replay and extracted rebuild."""
import argparse, hashlib, io, os, re, stat, subprocess, tempfile, zipfile
from pathlib import Path
HEAD='2a5985efd6e4cb00d6e59fe65787158b9939cd5d'
TREE='e6e6dbff698df7b57145badf4454bae64089c750'
PINS={
15298549366:('phasespace','03cec64f5dc66b3b50edddc000b3e293b6a6294cdff9db92bfe73bdd28bb7a2d','phasespace.exe','phasespace_replay.exe',()),
15299540985:('chronogrid','eef1f133a23cde33878faa3c08ff4a0dc98041f290950704f3183627a4153684','chronogrid.exe','chronogrid_replay.exe',()),
15299451687:('xenoresonator','aaa8ecb621963fcb7deb19888ec31ed964d3687c297561772d9bc65138c3093b','Xenoresonator.exe','replay.exe',()),
15299257455:('chronomorph','2167fe37d8e5027064ce63a029ec147b587a95e961a581fd713dfa320d77c379','Chronomorph.exe','replay.exe',('runtime-test.exe','gate-test.exe')),
15298648907:('xenobio','b0be55b7337f739c8a7862af309474765ed88a7339450b895117c9071e6b0ef3','Xenobio.exe','xenobio_replay.exe',('xenobio_runtime_test.exe',)),
15299442296:('ecophon','3cb6382bede8ad1a1f548c03a3ee026ab836bb0dad99bc539e6938bdc63ebc8d','Ecophon.exe','replay.exe',('runtime-test.exe','recovery-test.exe')),
15299337721:('phosphor','ed8cd4e606fe62e5ecc75c89810b1fa3def0e05ce8b278b5c510795f8ac322eb','PHOSPHOR.exe','replay.exe',('audio-owner-test.exe','board-test.exe','desktop-test.exe','split-test.exe')),
15298764239:('grimoire','412b8d3c0f5cebacaf44db2b392e32b244625a43f78d216315a261c6f05064bc','Grimoire.exe','replay.exe',('audio-owner-test.exe','panel-test.exe','strip-test.exe','touch-test.exe')),
}
RAW={
'phasespace':('be94ca2e63315d0758b0ea47e330ab0abe3f3194','d5d69c269dd1a75c83c5e8bd0119533289ae93ba','31876e38318a6d397383955be139d3bbfb989d16','0a9ba2efa645971a50af0a318defec9634a89dd3'),
'chronogrid':('5f32f785d99ac7c5223ebf2b873afa72864310b6','1938c700c31b47188d571664594f1e9bfeb6e4bf','feb4c727c39c63f800da4c0a64578f6798882a52','d917f43d3912e4c2a1a4c40ce5fe58503c7c6ba3'),
}
def need(ok,why):
    if not ok: raise ValueError(why)
def sha(b): return hashlib.sha256(b).hexdigest()
def blob(b): return hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()
def members(raw):
    out={}; seen={}
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        for e in z.infolist():
            n=e.filename.rstrip('/')
            parts=n.split('/')
            need(n and not any(c in n for c in '\\:\x00') and all(p not in ('','.','..') and not p.endswith((' ','.')) and not re.fullmatch(r'(?i)(CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9])(?:\..*)?',p) for p in parts), 'unsafe path '+n)
            need(n.casefold() not in seen and not stat.S_ISLNK(e.external_attr>>16),'alias/link '+n)
            seen[n.casefold()]=n
            if not e.is_dir():
                need(Path(n).suffix.lower() not in ('.bin','.elf','.hex','.uf2','.img'),'firmware '+n)
                out[n]=z.read(e)
    # Reject file-as-parent and implicit directory case aliases before extraction.
    paths={}
    for n in seen.values():
        parts=n.split('/')
        for i in range(1,len(parts)+1):
            p='/'.join(parts[:i]); k=p.casefold()
            need(k not in paths or paths[k]==p,'directory alias '+p); paths[k]=p
            if i<len(parts): need(p not in out,'file parent '+p)
    return out
def verify(raw,pin):
    name,digest,app,replay,extra=pin
    need(sha(raw)==digest,'outer digest '+name)
    outer=members(raw); zs=[n for n in outer if n.endswith('.zip')]; need(len(zs)==1,'inner ZIP count')
    inner=outer[zs[0]]
    for n,b in outer.items():
        if n.endswith('.sha256'): need(b.decode().split()[0].lower()==sha(inner),'inner sidecar')
    files=members(inner); manifests=[n for n in ('SHA256SUMS.txt','manifest.sha256') if n in files]; need(len(manifests)==1,'manifest')
    m=manifests[0]; checked=set()
    for line in files[m].decode('utf-8-sig').splitlines():
        h,n=line.split(maxsplit=1); n=n.lstrip('*').removeprefix('./').replace('\\','/')
        need(n in files and n not in checked and sha(files[n])==h.lower(),'manifest '+n); checked.add(n)
    need(checked==set(files)-{m},'manifest coverage')
    pins=files['SOURCE.txt'].decode().splitlines() if 'SOURCE.txt' in files else [files[n].decode().strip() for n in ('source-commit.txt','source-tree.txt')]
    need(pins==[HEAD,TREE],'source pin '+name)
    exes={app,replay,*extra}; need({n for n in files if n.lower().endswith('.exe')}==exes and all(files[n][:2]==b'MZ' for n in exes),'exe inventory')
    if name in RAW:
        for n,h in zip(('CMakeLists.txt','core.hpp','replay.cpp','windows.cpp'),RAW[name]): need(blob(files[f'source/instruments/{name}/{n}'])==h,'raw Git identity '+n)
    return files,len(checked),sha(inner)
def compare(files,media):
    expected={n[6:]:b for n,b in files.items() if n.startswith('media/') and n.endswith(('.wav','.ppm'))}
    actual={p.name:p.read_bytes() for p in media.iterdir() if p.suffix in ('.wav','.ppm')}
    need(expected and actual==expected,'exact media mismatch'); return len(expected)
def execute(root,files,pin):
    name,_,app,replay,extra=pin; need(os.name=='nt','actual Windows required')
    env={k:v for k,v in os.environ.items() if k.upper() not in ('GH_TOKEN','GITHUB_TOKEN','GH_ENTERPRISE_TOKEN','GITHUB_ENTERPRISE_TOKEN')}
    def run(cmd,cwd=root): subprocess.run([str(x) for x in cmd],cwd=cwd,env=env,check=True,timeout=300)
    media=root/'QA original media'; media.mkdir(); run([root/replay,media])
    for e in extra: run([root/e,media/'runtime.ppm'] if name=='xenobio' else [root/e])
    print(name,'PASS exact original media',compare(files,media),flush=True); run([root/app,'--smoke'])
    if name in RAW:
        src=root/'source'/'instruments'/name; build=root/'QA extracted build'; rebuilt=root/'QA rebuilt media'; rebuilt.mkdir()
        run(['cmake','-S',src,'-B',build,'-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded'])
        run(['cmake','--build',build,'--config','Release']); run(['ctest','--test-dir',build,'-C','Release','--output-on-failure'])
        run([build/'Release'/replay,rebuilt]); run([build/'Release'/app,'--smoke'])
        print(name,'PASS extracted rebuild exact media',compare(files,rebuilt),flush=True)
    print(name,'PASS actual Windows graphical smoke',flush=True)
def main():
    p=argparse.ArgumentParser(); p.add_argument('--local',type=Path);p.add_argument('--execute',action='store_true');a=p.parse_args()
    failed=[]
    with tempfile.TemporaryDirectory(prefix='QA033 extracted ') as tmp:
        for aid,pin in PINS.items():
            name=pin[0]
            try:
                raw=(a.local/f'github-actions-artifact-{aid}.zip').read_bytes() if a.local else subprocess.check_output(['gh','api',f'repos/techrote/cyd-SYNTH-VIBEWARE/actions/artifacts/{aid}/zip'],timeout=180)
                files,count,inner=verify(raw,pin); root=Path(tmp)/name/'owner audition'; root.mkdir(parents=True)
                for n,b in files.items():
                    f=root/n; f.parent.mkdir(parents=True,exist_ok=True); f.write_bytes(b); need(f.read_bytes()==b,'extraction '+n)
                print(name,'PASS manifest',count,'inner SHA256',inner,flush=True)
                if a.execute: execute(root,files,pin)
            except Exception as e:
                print(name,'FAIL',repr(e),flush=True);failed.append(name)
    need(not failed,'failed: '+','.join(failed))
if __name__=='__main__': main()
