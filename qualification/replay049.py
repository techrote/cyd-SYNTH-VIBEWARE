import hashlib, io, json, os, subprocess, tempfile, zipfile
from pathlib import Path
from replay047 import members, need, sha
HEAD='a99c13ddd5861980a84ae1e27226758599e44c68'
TREE='403c674fb8f7b8f33f4d86a5e783f20d957f95bd'
REPO='techrote/cyd-SYNTH-VIBEWARE'
AID=15341589622
DIGEST='fd1323f1e37ac02a229964e5796795e24d7e659659aaa71796e94c76717a43e0'
def main():
    need(os.name=='nt','Windows only')
    src=Path('candidate').resolve()
    harness=Path(__file__).with_name('qa049_grimoire.cpp').resolve()
    for expr,expected in [('HEAD',HEAD),('HEAD^{tree}',TREE)]:
        need(subprocess.check_output(['git','-C',str(src),'rev-parse',expr],text=True).strip()==expected,'checkout')
    raw=subprocess.check_output(['gh','api',f'repos/{REPO}/actions/artifacts/{AID}/zip'],timeout=180)
    need(sha(raw)==DIGEST,'outer digest')
    outer=members(raw)
    inner=outer['Grimoire-Windows.zip']
    need(sha(inner)==outer['Grimoire-Windows.sha256'].decode().split()[0].lower(),'inner digest')
    files=members(inner);seen=set()
    for line in files['SHA256SUMS.txt'].decode('utf-8-sig').splitlines():
        h,n=line.split(maxsplit=1);n=n.lstrip('*').replace('\\','/')
        need(n in files and n not in seen and sha(files[n])==h.lower(),'manifest '+n);seen.add(n)
    need(seen==set(files)-{'SHA256SUMS.txt'} and len(seen)==54,'coverage')
    need(files['SOURCE.txt'].decode('utf-8-sig').splitlines()==[HEAD,TREE],'source receipt')
    names='audio_owner_test.cpp audio_owner.hpp platformio.ini core.hpp panel_test.cpp panel.hpp register_default_test.cpp register_test.cpp replay.cpp strip_test.cpp strip.hpp touch_test.cpp touch.hpp windows.cpp target/main.cpp'.split()
    # Verify native source and independently pinned dependency Git blob identities.
    for n in names:
        expected=subprocess.check_output(['git','-C',str(src),'cat-file','blob',HEAD+':instruments/fm1-ports/grimoire/'+n])
        need(files[n]==expected,'raw source '+n)
    for n,h in [('clock_sink.hpp','0cc9887b6325cf79b414d5ef026c4c20946bfbf8'),('predecessor_core.hpp','32257b4dd0ca79d2f365c4c6990fd584c7a71a66')]:
        b=files[n];need(hashlib.sha1(('blob '+str(len(b))+'\0').encode()+b).hexdigest()==h,'dependency '+n)
    env={k:v for k,v in os.environ.items() if k.upper() not in ('GH_TOKEN','GITHUB_TOKEN','GH_ENTERPRISE_TOKEN','GITHUB_ENTERPRISE_TOKEN')}
    cxx=Path(os.environ['QA049_CXX']);need(cxx.is_file(),'compiler')
    env['PATH']=str(cxx.parent)+os.pathsep+env['PATH']
    with tempfile.TemporaryDirectory(prefix='QA049 extracted ') as td:
        root=Path(td)/'owner audition';root.mkdir()
        for n,b in files.items():
            p=root/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b);need(p.read_bytes()==b,'extract '+n)
        def run(*args): subprocess.run([str(a) for a in args],cwd=root,env=env,check=True,timeout=240)
        expected={n[6:]:b for n,b in files.items() if n.startswith('media/')}
        def media(name,replay,reg):
            out=root/name;out.mkdir();run(replay,out);run(reg,out)
            need({p.name:p.read_bytes() for p in out.iterdir() if p.is_file()}==expected,'media '+name)
        run(root/'Grimoire.exe','--smoke')
        for n in ('audio-owner-test.exe','panel-test.exe','strip-test.exe','touch-test.exe','register-default-test.exe'): run(root/n)
        media('extracted media',root/'replay.exe',root/'register-test.exe')
        flags=['-std=c++17','-O2','-static']
        run(cxx,*flags,'windows.cpp','-o','rebuilt.exe','-lwinmm','-lgdi32','-luser32')
        run(root/'rebuilt.exe','--smoke')
        run(cxx,*flags,'replay.cpp','-o','rebuilt-replay.exe')
        run(cxx,*flags,'register_test.cpp','-o','rebuilt-register.exe')
        media('rebuilt media',root/'rebuilt-replay.exe',root/'rebuilt-register.exe')
        run(cxx,*flags,'-I',root,harness,'-o','qa049-gui.exe','-lwinmm','-lgdi32','-luser32')
        run(root/'qa049-gui.exe')
    Path('qa049-grimoire.json').write_text(json.dumps(dict(source=HEAD,tree=TREE,artifact=AID,manifest='54/54 PASS',graphical='PASS',held_panic='2/2 PASS',register='PASS',media='exact',clean_rebuild='PASS',endpoint='NOT RUN',physical='HOLD'),indent=2)+'\n')
if __name__=='__main__':main()
