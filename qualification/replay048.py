"""QA048: independent R1R4 extracted Windows qualification, no endpoint claim."""
import hashlib, io, json, os, re, struct, subprocess, sys, tempfile, zipfile
from pathlib import Path, PurePosixPath

REPO="techrote/cyd-SYNTH-VIBEWARE"
SOURCE="92ced2861f1238770a8548a972fd31e9069221f7"
TREE="a5ab6bfc8857c9c7f617bc2ca529ddf3eeb2b7bc"
HARNESS="483be54846c497bc4b6bd29461965e3ae392adf8"
OUTER="7a88176982cdd5894d54ef62feee86efbd65e4016caf63f24dd1a7af3e05af24"
INNER="290363d20b2643c7a2377c50bbf7ac6fc561457848aadce2623289005eb4346a"
ARTIFACT=15333686574

def need(ok, message):
    if not ok: raise RuntimeError(message)
def sha(b): return hashlib.sha256(b).hexdigest()
def git(src,*args):
    return subprocess.check_output(["git","-C",str(src),*args],timeout=30)
def archive(raw):
    files={}
    with zipfile.ZipFile(io.BytesIO(raw)) as z:
        need(z.testzip() is None,"ZIP CRC")
        for info in z.infolist():
            name=info.filename.replace("\\","/")
            path=PurePosixPath(name)
            need(not path.is_absolute() and not any(p in ("..",".") or ":" in p for p in path.parts),"unsafe path "+name)
            if info.is_dir(): continue
            need(name==str(path) and all(k.casefold()!=name.casefold() for k in files),"ambiguous path "+name)
            files[name]=z.read(info)
    return files
def verify(raw):
    need(sha(raw)==OUTER,"outer SHA256")
    outer=archive(raw)
    need(set(outer)=={"cluster-native-windows.zip","cluster-native-windows.sha256"},"outer inventory")
    inner=outer["cluster-native-windows.zip"]
    need(sha(inner)==INNER and outer["cluster-native-windows.sha256"].decode("utf-8-sig").strip().lower()==INNER,"inner digest")
    files=archive(inner)
    manifest={}
    for line in files["files.sha256"].decode("utf-8-sig").splitlines():
        m=re.fullmatch(r"([0-9a-fA-F]{64})  (.+)",line)
        need(m is not None,"manifest syntax")
        digest,name=m.groups();name=name.replace("\\","/")
        need(name not in manifest,"duplicate manifest entry")
        manifest[name]=digest.lower()
    need(len(manifest)==58 and set(manifest)==set(files)-{"files.sha256"},"manifest coverage")
    for name,digest in manifest.items(): need(sha(files[name])==digest,"payload "+name)
    for name,expected in (("source-pr-head.txt",SOURCE),("source-commit.txt",SOURCE),("source-tree.txt",TREE),("harness-commit.txt",HARNESS)):
        need(files[name].decode("utf-8-sig").strip()==expected,name)
    exes={n:b for n,b in files.items() if n.endswith(".exe")}
    need(len(exes)==23,"executable count")
    for n,b in exes.items():
        need(len(b)>64 and b[:2]==b"MZ","DOS "+n)
        pe=struct.unpack_from("<I",b,60)[0]
        need(b[pe:pe+6]==b"PE\0\0\x64\x86","x64 PE "+n)
    return files
def main():
    need(os.name=="nt","Windows required")
    src=Path("candidate").resolve()
    fixture=Path(__file__).with_name("qa048_hybrid.cpp").resolve()
    report={"source":SOURCE,"tree":TREE,"artifact":ARTIFACT,"endpoint":"NOT RUN","cleanup_failure_process_exit":"NOT RUN","target":"NOT RUN (desktop corrective delta)","physical":"HOLD"}
    env={k:v for k,v in os.environ.items() if k.upper() not in ("GH_TOKEN","GITHUB_TOKEN","GH_ENTERPRISE_TOKEN","GITHUB_ENTERPRISE_TOKEN")}
    try:
        need(git(src,"rev-parse","HEAD").decode().strip()==SOURCE,"source checkout")
        need(git(src,"rev-parse","HEAD^{tree}").decode().strip()==TREE,"source tree")
        raw=subprocess.check_output(["gh","api",f"repos/{REPO}/actions/artifacts/{ARTIFACT}/zip"],timeout=180)
        files=verify(raw)
        report["custody"]="PASS 58 payload hashes, 23 x64 PE"
        for name,b in files.items():
            if name.endswith(".py") or name=="README.md":
                original=git(src,"cat-file","blob",SOURCE+":cluster/"+name)
                need(b.replace(b"\r\n",b"\n")==original.replace(b"\r\n",b"\n"),"script source "+name)
        report["script_source"]="PASS (LF normalized)"
        with tempfile.TemporaryDirectory(prefix="QA048 independent ") as td:
            root=Path(td)/"extracted owner package";root.mkdir()
            for n,b in files.items():
                p=root/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b)
                need(p.read_bytes()==b,"extraction "+n)
            def run(*args,cwd=root,timeout=180):
                p=subprocess.run([str(a) for a in args],cwd=cwd,env=env,check=True,timeout=timeout,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,errors="replace")
                print(p.stdout,flush=True)
                return p.stdout
            receipt=run(root/"cluster_desktop_waveout_test.exe")
            for family in ("VECTORFIELD","REACTION"):
                need(family+": 7/7 modeled driver scenarios PASS" in receipt,"author fixture "+family)
            report["extracted_model"]="PASS 14/14"
            expected_exits={"normal":0,"open":2,"prepare":3,"reset":4,"unprepare":4,"close":4}
            for mode, code in expected_exits.items():
                proc=subprocess.run([str(root/"cluster_desktop_waveout_test.exe"),"--exit-"+mode],cwd=root,env=env,timeout=15,capture_output=True)
                need(proc.returncode==code,"extracted modeled process exit "+mode)
                print("extracted modeled exit",mode,code,flush=True)
            report["extracted_modeled_process_exit"]="PASS 6/6"
            for exe in ("cluster_field.exe","cluster_multi_field.exe","cluster_reaction_view.exe"):
                run(root/exe,"--smoke")
            run(sys.executable,root/"field_udp_smoke.py",root/"cluster_udp.exe",root/"cluster_field.exe")
            run(sys.executable,root/"spatial_view_smoke.py",root/"cluster_checkpoint_udp.exe",root/"cluster_reaction_view.exe","checkpoint")
            run(sys.executable,root/"multi_udp_test.py",root/"cluster_multi_udp.exe",root/"cluster_udp.exe")
            report["graphical_and_fault_rejoin"]="PASS"
            gallery=Path(td)/"fresh reaction gallery"
            run(root/"cluster_checkpoint.exe","--gallery",gallery)
            expected={n.split("/",1)[1]:b for n,b in files.items() if n.startswith("reaction-gallery/")}
            actual={p.name:p.read_bytes() for p in gallery.iterdir() if p.is_file()}
            need(len(expected)==9 and actual==expected,"gallery comparison")
            report["media"]="PASS 9 exact files"
            model=Path(td)/"independent fixture";model.mkdir()
            (model/"qa048_hybrid.cpp").write_bytes(fixture.read_bytes())
            header=git(src,"cat-file","blob",SOURCE+":cluster/desktop_waveout.hpp")
            need(hashlib.sha1(b"blob "+str(len(header)).encode()+b"\0"+header).hexdigest()=="924ed02a227a4f24e3d64a2c60bffab8e330f430","header pin")
            (model/"desktop_waveout.hpp").write_bytes(header)
            (model/"CMakeLists.txt").write_text("cmake_minimum_required(VERSION 3.16)\nproject(qa048 LANGUAGES CXX)\nset(CMAKE_CXX_STANDARD 17)\nadd_executable(qa048 qa048_hybrid.cpp)\n")
            build=Path(td)/"model build"
            run("cmake","-S",model,"-B",build)
            run("cmake","--build",build,"--config","Release",timeout=300)
            for mode in ("normal","open","prepare","write","reset","unprepare","close"):
                need(mode+" PASS" in run(build/"Release/qa048.exe",mode,timeout=15),"independent model "+mode)
            report["independent_msvc_model"]="PASS 7/7"
            for mode, code in {**expected_exits,"write":3}.items():
                proc=subprocess.run([str(build/"Release/qa048.exe"),mode,"exit"],cwd=root,env=env,timeout=15,capture_output=True)
                need(proc.returncode==code,"independent modeled process exit "+mode)
                print("independent modeled exit",mode,code,flush=True)
            report["cleanup_failure_process_exit"]="PASS 7/7 independent modeled exits; GUI wiring reviewed; actual endpoint NOT RUN"
    except Exception as e:
        report["error"]=str(e)
        raise
    finally:
        Path("qa048-hybrid.json").write_text(json.dumps(report,indent=2)+"\n")
if __name__=="__main__":main()
