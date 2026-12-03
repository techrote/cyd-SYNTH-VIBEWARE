"""QA043: independent XENOBIO successor archive and modeled teardown."""
import hashlib, json, os, subprocess, tempfile
from pathlib import Path
import replay041 as q

q.HEAD='d60ba81eaa7a9f0d59383bb108784d7d534ce41a'
q.TREE='8b03e4c19ccac84dce124f55338c91ed73c85cb5'
PIN=('Xenobio',15328887592,'659635802190772a06529ef35a57aa2cdb88db52dd3a686043e7516f077f2eb1','Xenobio.exe','xenobio_replay.exe',('xenobio_runtime_test.exe',),None)
def main():
    q.need(os.name=='nt','Windows required')
    src=Path('candidate').resolve()
    fixture=Path(__file__).with_name('qa043_xeno.cpp').resolve()
    env={k:v for k,v in os.environ.items() if k.upper() not in ('GH_TOKEN','GITHUB_TOKEN','GH_ENTERPRISE_TOKEN','GITHUB_ENTERPRISE_TOKEN')}
    for expr, expected in [('HEAD',q.HEAD),('HEAD^{tree}',q.TREE)]:
        q.need(subprocess.check_output(['git','-C',str(src),'rev-parse',expr],text=True).strip()==expected,'checkout pin')
    report={'source':q.HEAD,'target':'NOT RUN','physical':'HOLD','endpoint':'NOT RUN'}
    try:
        raw=subprocess.check_output(['gh','api',f'repos/{q.REPO}/actions/artifacts/{PIN[1]}/zip'],timeout=180)
        files=q.verify(raw,PIN)
        report['archive']='PASS'
        with tempfile.TemporaryDirectory(prefix='QA043 extracted ') as td:
            root=Path(td)/'owner audition';root.mkdir()
            for n,b in files.items():
                p=root/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
                q.need(p.read_bytes()==b,'extraction '+n)
            # Standalone author archive is CRLF, unlike QA041 cumulative package.
            # Require exact Git identities after only a documented LF conversion.
            for n in sorted(q.XENO_NATIVE):
                blob=subprocess.check_output(['git','-C',str(src),'cat-file','blob',q.HEAD+':instruments/xenobio/'+n])
                q.need(blob==files['source/'+n].replace(b'\r\n',b'\n'),'source '+n)
            report['source_identity']='PASS (LF normalized, not raw)'
            def run(*args,cwd=root,timeout=240):
                subprocess.run([str(a) for a in args],cwd=cwd,env=env,check=True,timeout=timeout)
            media=root/'QA reproduced media';media.mkdir()
            run(root/'xenobio_replay.exe',media)
            run(root/'xenobio_runtime_test.exe',media/'runtime.ppm')
            expected={n[6:]:b for n,b in files.items() if n.startswith('media/') and n.endswith(('.wav','.ppm'))}
            actual={p.name:p.read_bytes() for p in media.iterdir() if p.suffix in ('.wav','.ppm')}
            q.need(expected and actual==expected,'PCM/frame comparison')
            run(root/'Xenobio.exe','--smoke')
            report['extracted_graphical_pcm']='PASS'
            model=Path(td)/'independent model';model.mkdir()
            (model/'qa043_xeno.cpp').write_bytes(fixture.read_bytes())
            s=(root/'source/windows.cpp').read_text()
            body=s[s.index('static void audio(){'):s.index('static void point(')]
            (model/'audio_body.inc').write_text(body)
            for name in ('runtime.hpp','core.hpp'):
                (model/name).write_bytes((root/'source'/name).read_bytes())
            (model/'CMakeLists.txt').write_text('cmake_minimum_required(VERSION 3.16)\nproject(qa043 LANGUAGES CXX)\nset(CMAKE_CXX_STANDARD 17)\nadd_executable(qa043_xeno qa043_xeno.cpp)\n')
            build=Path(td)/'model build'
            run('cmake','-S',model,'-B',build)
            run('cmake','--build',build,'--config','Release',timeout=600)
            for mode in ('normal','open','prepare','write','reset','unprepare','close'):
                run(build/'Release/qa043_xeno.exe',mode,timeout=15)
            report['modeled_teardown']='7/7 PASS'
    except Exception as e:
        report['error']=str(e)
        raise
    finally:
        Path('qa043-xeno.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__': main()
