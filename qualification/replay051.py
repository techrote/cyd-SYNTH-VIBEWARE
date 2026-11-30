"""QA051: fresh cumulative Windows artifact replay, not physical audio acceptance."""
import hashlib, io, json, os, re, stat, subprocess, tempfile, zipfile
from pathlib import Path, PurePosixPath

HEAD = 'bf4a9dff7e81e13be19a2a6a93e115fd6b2f2774'
TREE = '07f3a687a465bc8a99d05c30409d7ab0fd462073'
REPO = 'techrote/cyd-SYNTH-VIBEWARE'
PINS = [
 ('PHASESPACE',15347700124,'f13601ff753aea4757ccb8e8e558a899bba893d92cf8d73d63b22d93869cd85c','phasespace.exe','phasespace_replay.exe',('phasespace_desktop_audio_test.exe',),'instruments/phasespace'),
 ('CHRONOGRID',15347048476,'0e33922c6ad9431cf4adcfa49a9e42f02e45b3cdf7f46d5af1168b667b1f9211','chronogrid.exe','chronogrid_replay.exe',('chronogrid_desktop_audio_test.exe',),'instruments/chronogrid'),
 ('Xenoresonator',15347108149,'16dc533fc9c74ed3379d79e3bb9f534eeb805a664fefd9572a7c5c0341c9e872','Xenoresonator.exe','replay.exe',('desktop-audio-test.exe',),None),
 ('Ecophon',15347088910,'f306dbf4ef83ba3eee6dd743e6d8aed3816d2bdc52132382e66f292271dfd88e','Ecophon.exe','replay.exe',('runtime-test.exe','recovery-test.exe'),None),
 ('Xenobio',15347436823,'adf175dcc9997f25d82c5c7881dd69173e27d5f69cffff73787d25578db0aba4','Xenobio.exe','xenobio_replay.exe',('xenobio_runtime_test.exe',),None),
 ('PHOSPHOR',15346774462,'659bd0a14a5b77bcf12cbcc36aa991bb79d6fe0909693a533f65f3d68a1efafa','PHOSPHOR.exe','replay.exe',('audio-owner-test.exe','board-test.exe','desktop-test.exe','split-test.exe'),None),
 ('Grimoire',15347476569,'e9671f87849acbb3d34a60973bee669b5927b241bf240d36190700c73e7ef4da','Grimoire.exe','replay.exe',('audio-owner-test.exe','panel-test.exe','strip-test.exe','touch-test.exe','register-test.exe','register-default-test.exe'),None),
 ('Chronomorph',15347555478,'d50431a225ee40aa038e1a45abd4f96611df960eebc44c4b54ad594b6a340b30','Chronomorph.exe','replay.exe',('runtime-test.exe','gate-test.exe','desktop-audio-test.exe'),None),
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
    if name in ('PHOSPHOR','Grimoire'):
        prefix='instruments/phosphor/' if name=='PHOSPHOR' else 'instruments/fm1-ports/grimoire/'
        for n in files:
            if n in ('clock_sink.hpp','predecessor_core.hpp'): continue
            if n.endswith(('.cpp','.hpp')) or n=='platformio.ini':
                yield n,prefix+n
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
            with tempfile.TemporaryDirectory(prefix='QA051 extracted ') as td:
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
                    if name=='Xenobio': run(root/exe,media/'runtime.ppm')
                    elif name=='Grimoire' and exe=='register-test.exe': run(root/exe,media)
                    else: run(root/exe)
                expected={n[6:]:b for n,b in files.items() if n.startswith('media/') and n.endswith(('.wav','.ppm'))}
                actual={p.name:p.read_bytes() for p in media.iterdir() if p.suffix in ('.wav','.ppm')}
                need(expected and actual==expected,'PCM/frame comparison')
                if name in PORT_NATIVE:
                    fixture=Path(td)/'modeled teardown';fixture.mkdir()
                    win=(root/'windows.cpp').read_text(encoding='utf-8')
                    start=win.index('static void audio(){'); end=win.index('static void send(){',start)
                    (fixture/'selected.inc').write_text(win[start:end],encoding='utf-8')
                    (fixture/'winmm_teardown_test.cpp').write_bytes(files['winmm_teardown_test.cpp'])
                    compiler=Path(os.environ['QA051_CXX'])
                    need(compiler.is_file(),'UCRT64 compiler missing')
                    env['PATH']=str(compiler.parent)+os.pathsep+env['PATH']
                    run(compiler,'-std=c++17','-O2','-Wall','-Wextra','-Werror','-I.', 'winmm_teardown_test.cpp','-o','teardown.exe','-static',cwd=fixture)
                    for mode in range(7): run(fixture/'teardown.exe',mode,cwd=fixture,timeout=15)
                    print(name,'extracted modeled teardown 7/7 PASS',flush=True)
                run(root/app,'--smoke')
                if name=='PHOSPHOR':
                    cxx=Path(os.environ['QA051_CXX'])
                    need(cxx.is_file(),'compiler')
                    sdk=cxx.parent.parent
                    env['PATH']=str(cxx.parent)+os.pathsep+env['PATH']
                    flags=['-std=c++17','-O2','-I',sdk/'include'/'SDL2']
                    run(cxx,*flags,'desktop.cpp','-o','rebuilt.exe','-lSDL2','-static-libgcc','-static-libstdc++')
                    run(root/'rebuilt.exe','--smoke')
                    harness=Path(__file__).with_name('qa051_phosphor.cpp').resolve()
                    run(cxx,*flags,'-I',root,harness,'-o','qa051-gui.exe','-lSDL2','-static-libgcc','-static-libstdc++')
                    run(root/'qa051-gui.exe')
                    run(cxx,'-std=c++17','-O2','replay.cpp','-o','rebuilt-replay.exe','-static')
                    rebuilt=Path(td)/'rebuilt phosphor media';rebuilt.mkdir()
                    run(root/'rebuilt-replay.exe',rebuilt)
                    need({p.name:p.read_bytes() for p in rebuilt.iterdir() if p.suffix in ('.wav','.ppm')}==expected,'PHOSPHOR rebuilt PCM/frame comparison')
                    print('PHOSPHOR clean rebuild and independent graphical held-contact cases PASS',flush=True)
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
    Path('qa051-windows.json').write_text(json.dumps(statuses,indent=2)+'\n',encoding='utf-8')
    if len(statuses)!=8 or any(v!='PASS' for v in statuses.values()): raise SystemExit(1)

if __name__=='__main__': main()
