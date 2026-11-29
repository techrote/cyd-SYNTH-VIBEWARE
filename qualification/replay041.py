"""QA041: fresh cumulative Windows artifact replay, not physical audio acceptance."""
import hashlib, io, json, os, re, stat, subprocess, tempfile, zipfile
from pathlib import Path, PurePosixPath

HEAD = 'a946043ea23058d2b0e76a101eb8d4432662b6d7'
TREE = '4029c8a6a4dc31221e18cabefaaaa9dbaf9db70f'
REPO = 'techrote/cyd-SYNTH-VIBEWARE'
PINS = [
 ('PHASESPACE',15323817936,'e66f6911c79d5be7080c3a69b1ae4ebd2f049de31b7d48cdb6c2e9d9d07a8544','phasespace.exe','phasespace_replay.exe',('phasespace_desktop_audio_test.exe',),'instruments/phasespace'),
 ('CHRONOGRID',15323977547,'b01393f809672405a15bd3328c445a503cfa20570f05e929f3909633a25a09cc','chronogrid.exe','chronogrid_replay.exe',('chronogrid_desktop_audio_test.exe',),'instruments/chronogrid'),
 ('Xenoresonator',15324216993,'18222021b450b6bb1d71edcf264a1f3b03fef1446f8a810c3862b82229024e6d','Xenoresonator.exe','replay.exe',('desktop-audio-test.exe',),None),
 ('Ecophon',15323826895,'10f6d62340e3fad63ead39a59d9d52f16669360fc17a5f416bd7bb9778ddd04a','Ecophon.exe','replay.exe',('runtime-test.exe','recovery-test.exe'),None),
 ('Xenobio',15324256814,'a9ea7e476f880565a73dad18c10d385de73025c6e5ff91a9374d9cd4a38b3584','Xenobio.exe','xenobio_replay.exe',('xenobio_runtime_test.exe',),None),
 ('PHOSPHOR',15323817968,'56476a7194b45ab5e834322fe4d003b8a55e0619fb03c6cbd042d5b23efbf75a','PHOSPHOR.exe','replay.exe',('audio-owner-test.exe','board-test.exe','desktop-test.exe','split-test.exe'),None),
 ('Grimoire',15323677221,'07b8a30e92b834f833ffe0dd3b87c1fa46435d075c1b3f700a11b0bc92264d7e','Grimoire.exe','replay.exe',('audio-owner-test.exe','panel-test.exe','strip-test.exe','touch-test.exe'),None),
 ('Chronomorph',15324212036,'16b28132e85f00cc10d31a526bb2dfe14c8f441e5c7c0b240da1675ee1156f04','Chronomorph.exe','replay.exe',('runtime-test.exe','gate-test.exe','desktop-audio-test.exe'),None),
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
CHRONO_NATIVE = set('core.hpp replay.cpp runtime.hpp runtime_test.cpp target_gate.hpp target_gate_test.cpp windows.cpp desktop_audio.hpp desktop_audio_test.cpp'.split())
def source_pairs(name, files):
    if name == 'Xenobio':
        need({'source/'+n for n in XENO_NATIVE} <= files.keys(), 'missing XENOBIO native source')
    if name == 'Chronomorph':
        need(CHRONO_NATIVE <= files.keys(), 'missing Chronomorph native source')
    for n in files:
        if n.startswith('source/') and n.endswith(('.cpp','.hpp','.h','.c','CMakeLists.txt')):
            yield n, ('instruments/xenobio/' if name == 'Xenobio' else '')+n[7:]
        elif name == 'Chronomorph' and n in CHRONO_NATIVE:
            yield n, 'instruments/fm1-ports/chronomorph/'+n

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
            with tempfile.TemporaryDirectory(prefix='QA041 extracted ') as td:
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
    Path('qa041-windows.json').write_text(json.dumps(statuses,indent=2)+'\n',encoding='utf-8')
    if len(statuses)!=8 or any(v!='PASS' for v in statuses.values()): raise SystemExit(1)

def audit_target():
    src=Path('candidate').resolve()
    def git(*args): return subprocess.check_output(['git','-C',str(src),*args],text=True).strip()
    need(git('rev-parse','HEAD')==HEAD and git('rev-parse','HEAD^{tree}')==TREE,'candidate pin')
    prior='c57753b6fbf4edb91241175929e684ca18ca9cef'
    prior_tree='787f107682baee6aca3bc87f4e7b740baed8399d'
    need(git('rev-parse','HEAD^')==prior and git('rev-parse',prior+'^{tree}')==prior_tree,'parent pin')
    need(set(git('diff','--name-only',prior,HEAD).splitlines())=={'.github/workflows/port-chronomorph.yml','integration/closure-ledger.md'},'non-target-only diff')
    raw=subprocess.check_output(['gh','api',f'repos/{REPO}/actions/artifacts/15322932287/zip'],timeout=180)
    need(sha(raw)=='81353db28a1d16adfaeade15364d8feddabf70a43275a75e2635bb8bde943fa3','target archive digest')
    f=members(raw)
    profiles=set('cyd-phasespace cyd-chronogrid cyd-xenobio cyd-port-xeno cyd-port-chrono cyd-port-ecophon cyd-port-ecophon-timer cyd-phosphor-frontpanel cyd-grimoire-frontpanel'.split())
    status=dict(line.split() for line in f['profile-status.tsv'].decode().splitlines())
    need(status==dict.fromkeys(profiles,'PASS'),'profile results')
    for profile in sorted(profiles):
        prefix=profile+'/'
        m=f[prefix+'SHA256SUMS'].decode().splitlines()
        seen=set()
        for line in m:
            digest,n=line.split(maxsplit=1)
            n=n.lstrip('*')
            need(n not in seen and sha(f[prefix+n])==digest,'target receipt '+prefix+n)
            seen.add(n)
        need(seen=={'source.txt','platformio.ini','build.log','packages.txt','firmware.map','elf.sha256','notice-hashes.txt'},'target inventory '+profile)
        need(f[prefix+'source.txt'].decode().splitlines()==[prior,prior_tree],'target source '+profile)
        need(bool(f[prefix+'firmware.map']),'empty map '+profile)
        print(profile,'predecessor map/manifest verified, target inputs unchanged',flush=True)
    Path('qa041-target.json').write_text(json.dumps({'predecessor':prior,'successor':HEAD,'disposition':'PASS predecessor receipts; successor source-equivalent, not freshly independently compiled','profiles':sorted(profiles)},indent=2)+'\n',encoding='utf-8')

if __name__=='__main__':
    import sys
    if sys.argv[1:]==['--audit-target']: audit_target()
    else: main()
