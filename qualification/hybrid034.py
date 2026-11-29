"""Independent exact M31 archive replay. No physical devices or firmware."""
import argparse, os, subprocess, sys, tempfile
from pathlib import Path
from replay033 import members, need, sha
AID=15287739467
OUTER='e104fe1316ba9a4afb73ba3b2646792dc19e369d0562914e6d53a8ef90dcc406'
INNER='c7ab6bb83b9e497fac7dd14cdeebffb397f5f70f767fbf2ed19b1bc04e671666'
HEAD='6cf297f13ea216cbbc93c0db2958fa6e5406410c'
CHECKOUT='07503768bd769b69c6ee715ee8099ea3198891d5'
TREE='b25c975b479a698671f0be318846e9f11671fa30'
def verify(raw):
    need(sha(raw)==OUTER,'outer digest'); outer=members(raw)
    need(set(outer)=={'cluster-native-windows.zip','cluster-native-windows.sha256'},'outer inventory')
    inner=outer['cluster-native-windows.zip']; need(sha(inner)==INNER==outer['cluster-native-windows.sha256'].decode().strip().lower(),'inner digest')
    files=members(inner); checked=set()
    for line in files['files.sha256'].decode('utf-8-sig').splitlines():
        h,n=line.split(maxsplit=1); n=n.replace(chr(92),'/')
        need(n in files and n not in checked and sha(files[n])==h.lower(),'manifest '+n); checked.add(n)
    need(checked==set(files)-{'files.sha256'} and len(checked)==55,'manifest coverage')
    for key,pin in [('source-pr-head.txt',HEAD),('source-commit.txt',CHECKOUT),('source-tree.txt',TREE)]:
        need(files[key].decode().strip()==pin,key)
    exes=[n for n in files if n.endswith('.exe')]; need(len(exes)==22 and all(files[n][:2]==b'MZ' for n in exes),'PE inventory')
    print('PASS M31 exact archive, 55 manifest entries, 22 PE files',flush=True); return files
def execute(root,files):
    need(os.name=='nt','actual Windows runner required')
    env={k:v for k,v in os.environ.items() if k.upper() not in ('GH_TOKEN','GITHUB_TOKEN','GH_ENTERPRISE_TOKEN','GITHUB_ENTERPRISE_TOKEN')}
    def run(*cmd):
        print('EXECUTE',*cmd,flush=True); subprocess.run([str(x) for x in cmd],cwd=root,env=env,check=True,timeout=300)
    def exe(name,*args): run(root/(name+'.exe'),*args)
    def py(name,*args): run(sys.executable,root/(name+'.py'),*[root/(a+'.exe') if a.startswith('cluster_') else a for a in args])
    for n in ('cluster_pairing','cluster_spatial_bench','cluster_native','cluster_dual_test','cluster_multi_test','cluster_multi_field_test','cluster_bench_test','cluster_lan_test','cluster_ble_test','cluster_spatial','cluster_reaction','cluster_reaction_bench','cluster_spatial_handoff','cluster_checkpoint'):
        exe(n)
    exe('cluster_field_replay',root/'QA replay field'); exe('cluster_dual_test',root/'QA replay dual.wav')
    for n,actual in [('field-demo.wav','QA replay field.wav'),('field-demo.ppm','QA replay field.ppm'),('dual-demo.wav','QA replay dual.wav')]:
        need((root/actual).read_bytes()==files[n],'exact replay '+n)
    for n in ('cluster_field','cluster_multi_field','cluster_reaction_view'): exe(n,'--smoke')
    for n,args in [('udp_test',('cluster_udp',)),('field_udp_smoke',('cluster_udp','cluster_field')),('dual_udp_test',('cluster_dual_udp',)),('multi_udp_test',('cluster_multi_udp','cluster_udp')),('multi_field_smoke',('cluster_udp','cluster_multi_field')),('spatial_udp_test',('cluster_spatial',)),('spatial_udp_test',('cluster_reaction',)),('spatial_view_smoke',('cluster_reaction','cluster_reaction_view')),('spatial_view_smoke',('cluster_checkpoint_udp','cluster_reaction_view','checkpoint')),('checkpoint_udp_test',('cluster_checkpoint_udp',))]: py(n,*args)
    for n in ('bench_capture_test','transport_capture_test','spatial_capture_test','checkpoint_capture_test'): py(n)
    gallery=root/'QA reaction replay'; exe('cluster_checkpoint','--gallery',gallery)
    expected={n.split('/',1)[1]:b for n,b in files.items() if n.startswith('reaction-gallery/')}; actual={p.name:p.read_bytes() for p in gallery.iterdir() if p.is_file()}
    need(expected==actual,'gallery exact replay'); print('PASS actual extracted Windows M31 graphical, PCM and UDP replay',flush=True)
def main():
    p=argparse.ArgumentParser();p.add_argument('--local',type=Path);p.add_argument('--execute',action='store_true');a=p.parse_args()
    raw=a.local.read_bytes() if a.local else subprocess.check_output(['gh','api',f'repos/techrote/cyd-SYNTH-VIBEWARE/actions/artifacts/{AID}/zip'],timeout=180)
    files=verify(raw)
    with tempfile.TemporaryDirectory(prefix='QA034 M31 extracted ') as t:
        root=Path(t)/'owner audition';root.mkdir()
        for n,b in files.items():
            p=root/n;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b);need(p.read_bytes()==b,'extraction '+n)
        if a.execute: execute(root,files)
if __name__=='__main__':main()
