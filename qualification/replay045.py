"""QA045: independent corrective desktop replay; no physical or release admission."""
import hashlib, json, os, subprocess, tempfile, struct
from pathlib import Path
import replay041 as q

PINS=[
 ('PHASESPACE',15331090224,'0d72e63e8fb6791307ab99a728aa539586abffba0cae97160e923dc3a6f14b11','d8f9da2eeab9d2fac3759d2a1c7dd9f81da69333315e33463846598fee169f4c','phasespace.exe','phasespace_replay.exe',(), '0092683230304aa08763bea80d728093de56f086',None),
 ('CHRONOGRID',15330772752,'5dbb52f9e727d89cdc7e3ac27a7d5a0c14972d76189aa258d28cf9912347d7ce','57ecfcdfcae2035fb2e0c9e920fe1ed7e42e7afd943d6881815f58f948899ded','chronogrid.exe','chronogrid_replay.exe',(), '7310e48a52016a761d40782eddc01da3f97ad2db','f05e7d958af9c7fc13eb93357ed538839ccbcd19'),
 ('Xenoresonator',15330407177,'0ec961ccade40d3289db728f45965e08c422bab1cd4696c292692ed748ea08b1','38bbeb668f4b158b9343f90602652ea2139e661238250f473ae9a37226f00d2c','Xenoresonator.exe','replay.exe',('desktop-audio-test.exe',),None,None),
 ('Chronomorph',15332168406,'dfdc0d2e5bc06b92c67440c522eda195b2f1f7d4c8ad147e479b88490b1a21dd','f23d3609cd03814314785082936182d0662dd8b89b2182b4e9a1b4439281d26d','Chronomorph.exe','replay.exe',('runtime-test.exe','gate-test.exe','desktop-audio-test.exe'),'c4237488f6c1dcc99914e8bbf327b7079053ff0b','87b3986ce92835d4967e362e48fbb1194e67842c'),
]
HEADS={'PHASESPACE':'256b3b149140935cd0e3e56d73a45bb975abbfbc','CHRONOGRID':'7310e48a52016a761d40782eddc01da3f97ad2db','Xenoresonator':'4f01bf0c078c0471d3ed49b472b9ef68729ea4fb','Chronomorph':'c4237488f6c1dcc99914e8bbf327b7079053ff0b'}
PORT_BLOBS={
 'Xenoresonator':dict(zip('core.hpp desktop_audio_test.cpp desktop_audio.hpp exchange.hpp replay.cpp windows.cpp winmm_teardown_test.cpp'.split(),'26eb7ae004f5c5fe69535a7b143848b9fb622305 c46aab5fab3fe6ecec74c69e18a37e926e45ee94 941656dccf013f528a279ec461c52713b281b96b f1ff6cd64b5e544e140bbfde6d7686b3abe7456c 5b222111f0c2b934abbe53ed47ca6b9ad53c05ea b266d346c89be33d3ac81237e12bbe803dbced31 dee444d42526d73f344dccb35fbb2f703d6ca58a'.split())),
 'Chronomorph':dict(zip('core.hpp desktop_audio_test.cpp desktop_audio.hpp replay.cpp runtime_test.cpp runtime.hpp target_gate_test.cpp target_gate.hpp windows.cpp winmm_teardown_test.cpp'.split(),'d55a82e2db096456df496ea12cd41dce5c27c104 ae6ed35576ee1d2843bca79fb47ad9d4bdd45448 79b1aa37e1267658319d756cc22d7837bc69cab2 e5d4d91ec921e5a670c7fff968ee39fcb239ee38 c64356aa2836f4977e1e1f7d47d809c39c9ece41 190cd385bf36846595738160b49464d71f5c4f96 f2e4fe33fb30998366fdd062434edfc48a086fc1 5f2153068537b92ec502253e07f3cdfdc4cbd909 9619405d0f3789afc7d39b33c687aafc6fe00ab4 07c32612c769d3b98a0bd087dfac69adc972731e'.split())),
}
# Git blob identity is SHA1 of the canonical blob object, not a plain file hash.
def blob(b):
    b=b.replace(b'\r\n',b'\n')
    return hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()
def verify(raw,pin):
    name,aid,outer_sha,inner_sha,app,replay,tests,source,tree=pin
    q.need(q.sha(raw)==outer_sha,'outer digest')
    outer=q.members(raw)
    inner=[v for n,v in outer.items() if n.endswith('.zip')]
    q.need(len(inner)==1 and q.sha(inner[0])==inner_sha,'inner digest')
    for n,v in outer.items():
        if n.endswith('.sha256'): q.need(v.decode('utf-8-sig').split()[0].lower()==inner_sha,'inner receipt')
    f=q.members(inner[0])
    manifests=[n for n in ('manifest.sha256','SHA256SUMS.txt') if n in f]
    if name=='PHASESPACE': q.need(not manifests,'unexpected changed inventory')
    else:
        q.need(len(manifests)==1,'manifest missing')
        seen=set()
        for line in f[manifests[0]].decode('utf-8-sig').splitlines():
            h,n=line.split(maxsplit=1); n=n.lstrip('*').replace('\\','/')
            q.need(n not in seen and q.sha(f[n])==h.lower(),'manifest '+n);seen.add(n)
        q.need(seen==set(f)-set(manifests),'manifest coverage')
    if source:
        if 'SOURCE.txt' in f:
            q.need(f['SOURCE.txt'].decode('utf-8-sig').splitlines()==[source,tree],'source/tree')
        else:
            q.need(f['source-commit.txt'].decode('utf-8-sig').strip()==source,'source')
            if tree: q.need(f['source-tree.txt'].decode('utf-8-sig').strip()==tree,'tree')
    exes={app,replay,*tests}
    q.need({n for n in f if n.lower().endswith('.exe')}==exes,'executable inventory')
    for n in exes:
        b=f[n];q.need(len(b)>64 and b[:2]==b'MZ','DOS '+n)
        off=struct.unpack_from('<I',b,60)[0];q.need(b[off:off+6]==b'PE\0\0\x64\x86','x64 PE '+n)
    if name in PORT_BLOBS:
        expected=PORT_BLOBS[name]
        q.need({n for n in f if n.endswith(('.cpp','.hpp'))}==set(expected),'source inventory')
        for n,h in expected.items(): q.need(blob(f[n])==h,'source blob '+n)
    return f
def main():
    q.need(os.name=='nt','Windows required')
    report={}
    env={k:v for k,v in os.environ.items() if k.upper() not in ('GH_TOKEN','GITHUB_TOKEN','GH_ENTERPRISE_TOKEN','GITHUB_ENTERPRISE_TOKEN')}
    for pin in PINS:
        name,aid,_,_,app,replay,tests,_,_=pin
        r=report[name]={'head':HEADS[name],'artifact':aid,'physical':'HOLD','endpoint':'NOT RUN'}
        try:
            raw=subprocess.check_output(['gh','api',f'repos/{q.REPO}/actions/artifacts/{aid}/zip'],timeout=180)
            f=verify(raw,pin)
            r['custody']='PASS pinned archive; '+('author manifest MISSING' if name=='PHASESPACE' else 'complete manifest')
            r['package_source']='PASS LF-normalized native blobs' if name in PORT_BLOBS else 'BLOCKED native source omitted'
            if name=='Xenoresonator': r['package_provenance']='BLOCKED embedded commit/tree omitted; artifact metadata pin only'
            if name=='PHASESPACE': r['package_provenance']='BLOCKED embedded tree and manifest omitted'
            with tempfile.TemporaryDirectory(prefix='QA045 extracted ') as td:
                root=Path(td)/'owner audition';root.mkdir()
                for n,b in f.items():
                    p=root/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b);q.need(p.read_bytes()==b,'extract '+n)
                def run(*args,cwd=root,timeout=240):
                    subprocess.run([str(a) for a in args],cwd=cwd,env=env,check=True,timeout=timeout)
                media=root/'fresh media';media.mkdir()
                run(root/replay,media)
                for exe in tests: run(root/exe)
                expected={n[6:]:b for n,b in f.items() if n.startswith('media/') and n.endswith(('.wav','.ppm'))}
                actual={p.name:p.read_bytes() for p in media.iterdir() if p.suffix in ('.wav','.ppm')}
                q.need(expected and expected==actual,'exact PCM/frame reproduction')
                run(root/app,'--smoke')
                r['extracted_graphical_pcm']='PASS'
                if name in ('PHASESPACE','CHRONOGRID'):
                    src=Path(name.lower()+'-candidate').resolve()
                    got=subprocess.check_output(['git','-C',str(src),'rev-parse','HEAD'],text=True).strip()
                    q.need(got==HEADS[name],'clean checkout pin')
                    project=src/'instruments'/name.lower()
                    build=Path(td)/'clean checkout build'
                    run('cmake','-S',project,'-B',build,'-DCMAKE_BUILD_TYPE=Release','-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded')
                    run('cmake','--build',build,'--config','Release',timeout=600)
                    run('ctest','--test-dir',build,'-C','Release','--output-on-failure')
                    run(build/'Release'/app,'--smoke')
                    r['clean_checkout']='PASS (not extracted-source rebuild)'
        except Exception as e:
            r['error']=str(e)
        print(name,r,flush=True)
    Path('qa045-corrective.json').write_text(json.dumps(report,indent=2)+'\n')
    if any('error' in r for r in report.values()): raise SystemExit(1)
if __name__=='__main__': main()
