"""QA040: fresh cumulative Windows artifact replay, not physical audio acceptance."""
import hashlib, io, json, os, re, stat, subprocess, tempfile, zipfile
from pathlib import Path, PurePosixPath

HEAD = 'c57753b6fbf4edb91241175929e684ca18ca9cef'
TREE = '787f107682baee6aca3bc87f4e7b740baed8399d'
REPO = 'techrote/cyd-SYNTH-VIBEWARE'
PINS = [
 ('PHASESPACE',15320829150,'d8c7f0656012de7478b791ff76fa943957fac634ed0b30c890d96abc4bf0396f','phasespace.exe','phasespace_replay.exe',('phasespace_desktop_audio_test.exe',),'instruments/phasespace'),
 ('CHRONOGRID',15321587364,'5ed04ffe4ffc589877a36aea2b38114aec567b7d5d52b091978fc93a2882691e','chronogrid.exe','chronogrid_replay.exe',('chronogrid_desktop_audio_test.exe',),'instruments/chronogrid'),
 ('Xenoresonator',15321701774,'6412a39853f3aa9caa31df2bde9e64ffea5dcb6c28a89a5c562d74817ef47cbd','Xenoresonator.exe','replay.exe',('desktop-audio-test.exe',),None),
 ('Ecophon',15321359560,'06c05f51549e75bff7a2aa16740df28b4b2857eca02452d4ea661833647dd488','Ecophon.exe','replay.exe',('runtime-test.exe','recovery-test.exe'),None),
 ('Xenobio',15321528375,'6fc1db3d61340699f15feb1adb5f650b32686bad0b14376bf8d79cdc27ac9c84','Xenobio.exe','xenobio_replay.exe',('xenobio_runtime_test.exe',),None),
 ('PHOSPHOR',15320484793,'a1c45f05e0332f412240ec650ed4a73d3f5a4ab5d287972691f941024c10f9ed','PHOSPHOR.exe','replay.exe',('audio-owner-test.exe','board-test.exe','desktop-test.exe','split-test.exe'),None),
 ('Grimoire',15321831223,'9ff95aaff974cfbe825c2744291c31cf680f7176a07a77f8d7c288f3c471106f','Grimoire.exe','replay.exe',('audio-owner-test.exe','panel-test.exe','strip-test.exe','touch-test.exe'),None),
]
def need(ok, why):
    if not ok: raise ValueError(why)
def sha(b): return hashlib.sha256(b).hexdigest()
def members(raw):
    files, seen = {}, set()
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        for i in z.infolist():
            n=i.filename.rstrip('/')
            need(n and not any(c in n for c in '\\:\x00') and all(p not in ('','.','..') and not p.endswith((' ','.')) for p in n.split('/')), 'unsafe '+n)
            need(n.casefold() not in seen and not stat.S_ISLNK(i.external_attr >> 16), 'duplicate/link '+n)
            seen.add(n.casefold())
            need(i.file_size <= 64*1024*1024,'oversize '+n)
            if not i.is_dir():
                need(PurePosixPath(n).suffix.lower() not in ('.bin','.elf','.hex','.uf2','.img'),'firmware '+n)
                files[n]=z.read(i)
    return files
def verify(raw,pin):
    name,aid,digest,app,replay,tests,project=pin
    need(sha(raw)==digest,'outer digest')
    outer=members(raw)
    archives=[n for n in outer if n.endswith('.zip')]
    need(len(archives)==1,'one original archive')
    inner=outer[archives[0]]
    for n,b in outer.items():
        if n.endswith('.sha256'): need(b.decode().split()[0].lower()==sha(inner),'inner digest')
    f=members(inner)
    m=[n for n in ('SHA256SUMS.txt','manifest.sha256') if n in f]
    need(len(m)==1,'manifest count')
    seen=set()
    for line in f[m[0]].decode('utf-8-sig').splitlines():
        h,n=line.split(maxsplit=1)
        n=n.lstrip('*').removeprefix('./').replace('\\','/')
        need(n in f and n not in seen and sha(f[n])==h.lower(),'manifest '+n)
        seen.add(n)
    need(seen==set(f)-set(m),'manifest coverage')
    ids=f['SOURCE.txt'].decode('utf-8-sig').splitlines() if 'SOURCE.txt' in f else [f[n].decode('utf-8-sig').strip() for n in ('source-commit.txt','source-tree.txt')]
    need(ids==[HEAD,TREE],'source pin')
    exes={app,replay,*tests}
    need({n for n in f if n.lower().endswith('.exe')}==exes and all(f[n][:2]==b'MZ' for n in exes),'executable inventory')
    print(name,'manifest',len(seen),'inner SHA256',sha(inner),flush=True)
    return f
def main():
    need(os.name=='nt','Windows runner required')
    statuses={}
    env={k:v for k,v in os.environ.items() if k.upper() not in ('GH_TOKEN','GITHUB_TOKEN','GH_ENTERPRISE_TOKEN','GITHUB_ENTERPRISE_TOKEN')}
    src=Path('candidate').resolve()
    for expr, expected in [('HEAD',HEAD),('HEAD^{tree}',TREE)]:
        need(subprocess.check_output(['git','-C',str(src),'rev-parse',expr],text=True).strip()==expected,'checkout pin')
    for pin in PINS:
        name,aid,digest,app,replay,tests,project=pin
        try:
            raw=subprocess.check_output(['gh','api',f'repos/{REPO}/actions/artifacts/{aid}/zip'],timeout=180)
            files=verify(raw,pin)
            with tempfile.TemporaryDirectory(prefix='QA040 extracted ') as td:
                root=Path(td)/'owner audition';root.mkdir()
                for n,b in files.items():
                    p=root/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
                    need(p.read_bytes()==b,'extraction '+n)
                    if n.startswith('source/') and n.endswith(('.cpp','.hpp','.h','.c','CMakeLists.txt')):
                        blob=subprocess.check_output(['git','-C',str(src),'cat-file','blob',HEAD+':'+n[7:]])
                        need(blob==b,'raw source '+n)
                def run(*args,cwd=root,timeout=240):
                    subprocess.run([str(a) for a in args],cwd=cwd,env=env,check=True,timeout=timeout)
                media=root/'QA reproduced media';media.mkdir()
                run(root/replay,media)
                for exe in tests:
                    run(root/exe,media/'runtime.ppm') if name=='Xenobio' else run(root/exe)
                expected={n[6:]:b for n,b in files.items() if n.startswith('media/') and n.endswith(('.wav','.ppm'))}
                actual={p.name:p.read_bytes() for p in media.iterdir() if p.suffix in ('.wav','.ppm')}
                need(expected and actual==expected,'PCM/frame comparison')
                run(root/app,'--smoke')
                if project:
                    build=Path(td)/'clean extracted build'
                    run('cmake','-S',root/'source'/project,'-B',build,'-DCMAKE_BUILD_TYPE=Release','-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded')
                    run('cmake','--build',build,'--config','Release',timeout=600)
                    run('ctest','--test-dir',build,'-C','Release','--output-on-failure')
                    run(build/'Release'/app,'--smoke')
                statuses[name]='PASS'
        except Exception as e:
            statuses[name]='FAIL: '+str(e)
        print(name,statuses[name],flush=True)
    statuses['Chronomorph']='BLOCKED: exact-head author Windows source gate failed; no archive'
    Path('qa040-windows.json').write_text(json.dumps(statuses,indent=2)+'\n',encoding='utf-8')
    if any(v!='PASS' for n,v in statuses.items() if n!='Chronomorph'): raise SystemExit(1)
if __name__=='__main__': main()
