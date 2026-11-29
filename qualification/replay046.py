"""QA046: independent exact Ecophon archive replay. No endpoint or physical admission."""
import hashlib,json,os,subprocess,tempfile
from pathlib import Path
import replay045 as r
import replay041 as q
HEAD='db73c712e2d7e09ef6d833a889c39162058647f5'
TREE='3c5cee153e090ca5d335580f414c0e15ab67d2bb'
PIN=('Ecophon',15334377062,'9a21d05d51eb77c6f760a5c5f2b548708d75b019048b6ea13d9cdad17dec4392','d5f42e97362127bd57967c09408f6ca0c991fb2de56f6c49057c187b55c07322','Ecophon.exe','replay.exe',('runtime-test.exe','recovery-test.exe'),HEAD,TREE)
BLOBS=dict(zip('core.hpp runtime.hpp replay.cpp runtime_test.cpp recovery_test.cpp windows.cpp winmm_teardown_test.cpp'.split(),'6c0fb89340a95c7caada3454de62699d4f420125 84ce9b40e2181aa3f8e78329d030c1b3c13cd183 a4721229dc6d5d989f68cf3b427c09f5c4e4876f 401e72c6bfea9fc845d7473a4a4c48b7745cad8b 0dd5f0db203a7e027e3209fa3e08d51a36a3a4c4 88c8e83250290ad78d23c12c228c8ca0a8164857 d31b194b2f09ac054f92392d51ee5d98d100c3c4'.split()))
def verify(raw):
    f=r.verify(raw,PIN)
    q.need(set(BLOBS)=={n for n in f if n.endswith(('.cpp','.hpp'))},'native source inventory')
    for n,h in BLOBS.items(): q.need(r.blob(f[n])==h,'normalized Git blob '+n)
    q.need(len(f)==29,'payload count')
    return f
def main():
    q.need(os.name=='nt','Windows required')
    report={'head':HEAD,'tree':TREE,'artifact':PIN[1],'endpoint':'NOT RUN','physical':'HOLD'}
    try:
        raw=subprocess.check_output(['gh','api',f'repos/{q.REPO}/actions/artifacts/{PIN[1]}/zip'],timeout=180)
        f=verify(raw)
        report.update(custody='PASS',manifest_count=28,normalized_git_blobs=7)
        env={k:v for k,v in os.environ.items() if k.upper() not in ('GH_TOKEN','GITHUB_TOKEN','GH_ENTERPRISE_TOKEN','GITHUB_ENTERPRISE_TOKEN')}
        with tempfile.TemporaryDirectory(prefix='QA046 extracted ') as td:
            root=Path(td)/'owner audition';root.mkdir()
            for n,b in f.items():
                p=root/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b);q.need(p.read_bytes()==b,'extract '+n)
            def run(*args): subprocess.run([str(a) for a in args],cwd=root,env=env,check=True,timeout=240)
            media=root/'fresh media';media.mkdir()
            run(root/'replay.exe',media)
            run(root/'runtime-test.exe')
            run(root/'recovery-test.exe')
            expected={n[6:]:b for n,b in f.items() if n.startswith('media/') and n.endswith(('.wav','.ppm'))}
            actual={p.name:p.read_bytes() for p in media.iterdir() if p.suffix in ('.wav','.ppm')}
            q.need(len(expected)==10 and expected==actual,'exact PCM/frame reproduction')
            run(root/'Ecophon.exe','--smoke')
            report.update(extracted_graphical_pcm='PASS',exact_media=len(expected),runtime_recovery='PASS')
    except Exception as e:
        report['error']=str(e)
    print(report,flush=True)
    Path('qa046-ecophon.json').write_text(json.dumps(report,indent=2)+'\n')
    if 'error' in report: raise SystemExit(1)
if __name__=='__main__': main()
