"""Stage a pinned, non-adopted Xenoresonator display A/B experiment."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess

BASE = '260098ea439ccd0f34fef26d454e89f31de0720e'
BASE_TREE = '2274b606cfd0e6cf8c503adeeff681e8eaed6602'
PLATFORM = 'd33fbb23e5297871c1e6a8a51c022a6ade453024'
PLATFORM_TREE = 'c78526273607aa52e834f2f312507f578d2440ce'
PROJECT = 'instruments/fm1-ports/xenoresonator/'
RENDERER = 'platform/xenoresonator-strip/'
PINS = {'core.hpp': 'ae695f6c6b18c7a82d21805bc31d04717c1acc40',
        'exchange.hpp': 'b69d81eedb2ba27ddae39d69b2cc4cb5e65e0258',
        'target/main.cpp': 'fa046369b790d880436279af2731a442d569529e',
        'platformio.ini': '74e856f9d965b9ed8047bbafbfca65a66f0b6a0c'}
STRIP = '5f98e9f7197001de87fe29a9ae19aa01e5593e9d'
TEST = 'ba1fbb200f2ffac84127a5ef290434863ce56834'
OLD = b'for(int j=0;j<8;++j){for(int x=0;x<320;++x)line[x]=pixel(v,x,row+j);lcd.pushImage(0,row+j,320,1,line);}'
NEW = b'if(portx_strip::render(v,row,8,line,320*8))lcd.pushImage(0,row,320,8,line);'


def blob(data):
    return hashlib.sha1(b'blob %d\0' % len(data) + data).hexdigest()


def checked(data, expected):
    if blob(data) != expected:
        raise ValueError('Git blob identity mismatch: ' + expected)
    return data


def once(data, old, new):
    if data.count(old) != 1:
        raise ValueError('patch anchor missing or ambiguous')
    return data.replace(old, new, 1)


def patch(data):
    checked(data, PINS['target/main.cpp'])
    data = once(data, b'#include "../exchange.hpp"\n',
                b'#include "../exchange.hpp"\n#include "../strip.hpp"\n')
    data = once(data, b'static uint16_t line[320];', b'static uint16_t line[320*8];')
    return once(data, OLD, NEW)


def stage(files, strip, test, root):
    if set(files) != set(PINS):
        raise ValueError('baseline file set mismatch')
    for name, data in files.items():
        checked(data, PINS[name])
    checked(strip, STRIP)
    checked(test, TEST)
    variants = {'baseline': files, 'strip': dict(files, **{'target/main.cpp': patch(files['target/main.cpp']), 'strip.hpp': strip})}
    root.mkdir(parents=True, exist_ok=False)
    for label, sources in variants.items():
        for name, data in sources.items():
            dest = root / label / name
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(data)
    (root / 'strip_test.cpp').write_bytes(test)
    receipt = {'baseline_commit': BASE, 'baseline_tree': BASE_TREE,
               'platform_commit': PLATFORM, 'platform_tree': PLATFORM_TREE,
               'platform_test_blob': TEST, 'physical': 'HOLD', 'adopted': False,
               'sources': {label: {name: {'git_blob': blob(data), 'sha256': hashlib.sha256(data).hexdigest()}
                                   for name, data in sorted(sources.items())} for label, sources in variants.items()}}
    (root / 'source-receipt.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
    return receipt


def git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args])


def read(repo, commit, tree, prefix, names):
    if git(repo, 'rev-parse', 'HEAD').decode().strip() != commit or git(repo, 'rev-parse', 'HEAD^{tree}').decode().strip() != tree:
        raise ValueError('checkout identity mismatch: ' + commit)
    return {name: git(repo, 'show', commit + ':' + prefix + name) for name in names}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', type=Path, required=True)
    parser.add_argument('--platform', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    files = read(args.baseline, BASE, BASE_TREE, PROJECT, PINS)
    renderer = read(args.platform, PLATFORM, PLATFORM_TREE, RENDERER, ['strip.hpp', 'strip_test.cpp'])
    stage(files, renderer['strip.hpp'], renderer['strip_test.cpp'], args.out)


if __name__ == '__main__':
    main()
