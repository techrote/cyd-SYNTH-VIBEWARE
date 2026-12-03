"""Independent extracted replay of the frozen six-app integration."""
import argparse, hashlib, io, os, subprocess, tempfile, zipfile
from pathlib import Path

WRAPPER = '88d868a96f9574506fbf1379413edbb6e9672ae21d4c640a980ee0e06972244b'
APPS = {
    'Phasespace': ('phasespace.exe', 'phasespace_replay.exe', ()),
    'Chronogrid': ('chronogrid.exe', 'chronogrid_replay.exe', ()),
    'Xenoresonator': ('Xenoresonator.exe', 'replay.exe', ()),
    'Chronomorph': ('Chronomorph.exe', 'replay.exe', ('runtime-test.exe', 'gate-test.exe')),
    'Xenobio': ('Xenobio.exe', 'xenobio_replay.exe', ('xenobio_runtime_test.exe',)),
    'Ecophon': ('Ecophon.exe', 'replay.exe', ('runtime-test.exe', 'recovery-test.exe')),
}

def need(ok, message):
    if not ok: raise ValueError(message)

def sha(raw): return hashlib.sha256(raw).hexdigest()

def compare(name, files, media):
    expected = {n[6:]: b for n,b in files.items() if n.startswith('media/') and n.endswith(('.wav','.ppm'))}
    actual = {p.name:p.read_bytes() for p in media.iterdir() if p.suffix in ('.wav','.ppm')}
    need(expected and actual == expected, name+' exact media mismatch')
    print(name, 'PASS exact regenerated media', len(expected), flush=True)

def extract(raw, root):
    from replay017 import members, check_manifest, HEAD, TREE
    files = members(raw)
    manifest = next(n for n in ('SHA256SUMS.txt','manifest.sha256') if n in files)
    count = check_manifest(files, manifest)
    pins = files['SOURCE.txt'].decode().splitlines() if 'SOURCE.txt' in files else [files[n].decode().strip() for n in ('source-commit.txt','source-tree.txt')]
    need(pins == [HEAD,TREE], 'source identity')
    root.mkdir(parents=True)
    for n,b in files.items():
        p = root/n
        p.parent.mkdir(parents=True,exist_ok=True)
        p.write_bytes(b)
        need(p.read_bytes() == b, 'extracted bytes '+n)
    return files, count

def execute(name, files, root):
    need(os.name == 'nt', 'actual Windows required')
    app, replay, extra = APPS[name]
    env = {k:v for k,v in os.environ.items() if k.upper() not in ('GH_TOKEN','GITHUB_TOKEN','GH_ENTERPRISE_TOKEN','GITHUB_ENTERPRISE_TOKEN')}
    def run(exe,*args):
        subprocess.run([str(root/exe),*map(str,args)], cwd=root, env=env, check=True, timeout=180)
    media = root/'QA regenerated media'
    media.mkdir()
    run(replay, media)
    for exe in extra:
        run(exe, media/'runtime.ppm') if name == 'Xenobio' else run(exe)
    compare(name,files,media)
    run(app,'--smoke')
    print(name, 'PASS extracted graphical replay',flush=True)

def main():
    from replay017 import PINS, members, desktop, check_manifest
    p = argparse.ArgumentParser()
    p.add_argument('--collection',type=Path)
    p.add_argument('--execute',action='store_true')
    a = p.parse_args()
    payload = {}
    if a.collection:
        raw = a.collection.read_bytes()
        need(sha(raw) == WRAPPER, 'wrapper digest')
        bundle = members(raw)
        check_manifest(bundle,'SHA256SUMS.txt')
        payload = {n:bundle[n+'.zip'] for n in APPS}
    else:
        for aid,(name,digest,exe) in PINS.items():
            raw = subprocess.check_output(['gh','api',f'repos/techrote/cyd-SYNTH-VIBEWARE/actions/artifacts/{aid}/zip'],timeout=180)
            need(sha(raw)==digest, 'hosted artifact digest')
            payload[name],_ = desktop(members(raw),exe)
    need(set(payload)==set(APPS),'app set')
    with tempfile.TemporaryDirectory(prefix='QA018 extracted ') as tmp:
        for name, raw in payload.items():
            root = Path(tmp)/name/'owner audition'
            files,count = extract(raw,root)
            app,replay,extra = APPS[name]
            need({n for n in files if n.lower().endswith('.exe')} == {app,replay,*extra}, name+' executable inventory')
            print(name, 'PASS manifest and extraction',count,flush=True)
            if a.execute: execute(name,files,root)

if __name__ == '__main__': main()
