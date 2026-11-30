"""QA047: fresh cumulative Windows artifact replay, not physical audio acceptance."""
import hashlib, io, json, os, re, stat, subprocess, tempfile, zipfile
from pathlib import Path, PurePosixPath

HEAD = 'a4ceda144ad25525865d936d0b8f054fbfeb61b5'
TREE = '83483b659714bbb09778152522dae8662bd832e9'
REPO = 'techrote/cyd-SYNTH-VIBEWARE'
PINS = [
 ('PHASESPACE',15336699659,'187fef48933f7fc8cac52e8bfb1f57f19168c9861f0b8e201da176e8c08f5278','phasespace.exe','phasespace_replay.exe',('phasespace_desktop_audio_test.exe',),'instruments/phasespace'),
 ('CHRONOGRID',15337661123,'1a151617349f599668b2c8e68176ff536d3bbe9b007977916ed356543f1792b0','chronogrid.exe','chronogrid_replay.exe',('chronogrid_desktop_audio_test.exe',),'instruments/chronogrid'),
 ('Xenoresonator',15337835429,'8c50f8f8d1ae503750903dd65ee2893c2c84103ed6cb010eab4cd3e1aea31456','Xenoresonator.exe','replay.exe',('desktop-audio-test.exe',),None),
 ('Ecophon',15337686439,'160d5a8c9012842a9f4853362c4afc4636b04893d627fcff45755c0964e92da9','Ecophon.exe','replay.exe',('runtime-test.exe','recovery-test.exe'),None),
 ('Xenobio',15337142103,'4008d92c956c7e20958b9d3ceb12023bbb313f1bc140248b6a68968f2c1c84e8','Xenobio.exe','xenobio_replay.exe',('xenobio_runtime_test.exe',),None),
 ('PHOSPHOR',15336714553,'077e51e14bdca097dc22b3b25d56c5da1d63ecd0b365f5eba38f82f103554688','PHOSPHOR.exe','replay.exe',('audio-owner-test.exe','board-test.exe','desktop-test.exe','split-test.exe'),None),
 ('Grimoire',15336993347,'0be13b5692361cbb97ac97cfb60f2894d54699504c1d5b46ce00779a90972ff3','Grimoire.exe','replay.exe',('audio-owner-test.exe','panel-test.exe','strip-test.exe','touch-test.exe'),None),
 ('Chronomorph',15336759380,'d3c0192fc3d69f2416124387ce89ca3337dc14fa9a3dcee52007a946f573320e','Chronomorph.exe','replay.exe',('runtime-test.exe','gate-test.exe','desktop-audio-test.exe'),None),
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
XENO_NATIVE = set('CMakeLists.txt core.hpp labeled.hpp replay.cpp runtime.hpp runtime_test.cpp target_input.hpp target_input_test.cpp windows.cpp'.split())
PORT_NATIVE = {
    'Xenoresonator': set('core.hpp exchange.hpp replay.cpp windows.cpp desktop_audio.hpp desktop_audio_test.cpp winmm_teardown_test.cpp'.split()),
    'Chronomorph': set('core.hpp replay.cpp runtime.hpp runtime_test.cpp target_gate.hpp target_gate_test.cpp windows.cpp desktop_audio.hpp desktop_audio_test.cpp winmm_teardown_test.cpp'.split()),
    'Ecophon': set('core.hpp recovery_test.cpp replay.cpp runtime.hpp runtime_test.cpp sample_sink.hpp sample_sink_test.cpp target_gate.hpp target_gate_test.cpp windows.cpp winmm_teardown_test.cpp'.split()),
}
def source_pairs(name, files):
    if name == 'Xenobio':
        need({'source/'+n for n in XENO_NATIVE} <= files.keys(), 'missing XENOBIO native source')
    if name in PORT_NATIVE:
        need(PORT_NATIVE[name] <= files.keys(), 'missing port native source '+name)
    for n in files:
        if n.startswith('source/') and n.endswith(('.cpp','.hpp','.h','.c','CMakeLists.txt')):
            yield n, ('instruments/xenobio/' if name == 'Xenobio' else '')+n[7:]
        elif name in PORT_NATIVE and n in PORT_NATIVE[name]:
            yield n, 'instruments/fm1-ports/'+name.lower()+'/'+n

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
            with tempfile.TemporaryDirectory(prefix='QA047 extracted ') as td:
                root=Path(td)/'owner audition';root.mkdir()
                for n,b in files.items():
                    p=root/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
                    need(p.read_bytes()==b,'extraction '+n)
                for n, path in source_pairs(name, files):
                    blob=subprocess.check_output(['git','-C',str(src),'cat-file','blob',HEAD+':'+path])
                    need(blob==files[n],'raw source '+n)
                def run(*args,cwd=root,timeout=240):
                    subprocess.run([str(a) for a in args],cwd=cwd,env=env,check=True,timeout=timeout)
                media=root/'QA reproduced media';media.mkdir()
                run(root/replay,media)
                for exe in tests:
                    run(root/exe,media/'runtime.ppm') if name=='Xenobio' else run(root/exe)
                expected={n[6:]:b for n,b in files.items() if n.startswith('media/') and n.endswith(('.wav','.ppm'))}
                actual={p.name:p.read_bytes() for p in media.iterdir() if p.suffix in ('.wav','.ppm')}
                need(expected and actual==expected,'PCM/frame comparison')
                if name in PORT_NATIVE:
                    fixture=Path(td)/'modeled teardown';fixture.mkdir()
                    win=(root/'windows.cpp').read_text(encoding='utf-8')
                    start=win.index('static void audio(){'); end=win.index('static void send(){',start)
                    (fixture/'selected.inc').write_text(win[start:end],encoding='utf-8')
                    (fixture/'winmm_teardown_test.cpp').write_bytes(files['winmm_teardown_test.cpp'])
                    compiler=Path(r'C:\\msys64\\ucrt64\\bin\\g++.exe')
                    need(compiler.is_file(),'UCRT64 compiler missing')
                    env['PATH']=str(compiler.parent)+os.pathsep+env['PATH']
                    run(compiler,'-std=c++17','-O2','-Wall','-Wextra','-Werror','-I.', 'winmm_teardown_test.cpp','-o','teardown.exe','-static',cwd=fixture)
                    for mode in range(7): run(fixture/'teardown.exe',mode,cwd=fixture,timeout=15)
                    print(name,'extracted modeled teardown 7/7 PASS',flush=True)
                run(root/app,'--smoke')
                if project:
                    build=Path(td)/'clean extracted build'
                    run('cmake','-S',root/'source'/project,'-B',build,'-DCMAKE_BUILD_TYPE=Release','-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded')
                    run('cmake','--build',build,'--config','Release',timeout=600)
                    run('ctest','--test-dir',build,'-C','Release','--output-on-failure')
                    run(build/'Release'/app,'--smoke')
                    rebuilt=Path(td)/'rebuilt media';rebuilt.mkdir()
                    run(build/'Release'/replay,rebuilt)
                    need({p.name:p.read_bytes() for p in rebuilt.iterdir() if p.suffix in ('.wav','.ppm')}==expected,'rebuilt PCM/frame comparison')
                statuses[name]='PASS'
        except Exception as e:
            statuses[name]='FAIL: '+str(e)
        print(name,statuses[name],flush=True)
    Path('qa047-windows.json').write_text(json.dumps(statuses,indent=2)+'\n',encoding='utf-8')
    if len(statuses)!=8 or any(v!='PASS' for v in statuses.values()): raise SystemExit(1)

if __name__=='__main__': main()
