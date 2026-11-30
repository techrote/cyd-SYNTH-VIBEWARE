"""Exercise staging with the actual frozen source blobs, not mock firmware."""
import argparse
from pathlib import Path
import tempfile

import xeno_strip_ab as a


def reject(call):
    try:
        call()
    except (ValueError, FileExistsError):
        return
    raise AssertionError('invalid staging accepted')


def test(files, renderer):
    strip, fixture = renderer['strip.hpp'], renderer['strip_test.cpp']
    with tempfile.TemporaryDirectory(prefix='xeno strip A B ') as temp:
        root = Path(temp)
        first = a.stage(files, strip, fixture, root / 'first')
        second = a.stage(files, strip, fixture, root / 'second')
        assert first == second
        for name in a.PINS:
            assert (root / 'first/baseline' / name).read_bytes() == files[name]
            if name != 'target/main.cpp':
                assert (root / 'first/strip' / name).read_bytes() == files[name]
        modified = (root / 'first/strip/target/main.cpp').read_bytes()
        assert modified.count(a.NEW) == 1 and a.OLD not in modified
        restored = modified.replace(a.NEW, a.OLD).replace(b'line[320*8]', b'line[320]').replace(b'#include "../strip.hpp"\n', b'')
        assert restored == files['target/main.cpp']
        for name in a.PINS:
            changed = dict(files)
            changed[name] += b'\n'
            reject(lambda: a.stage(changed, strip, fixture, root / 'bad'))
        reject(lambda: a.stage(files, strip + b'\n', fixture, root / 'bad'))
        reject(lambda: a.stage(files, strip, fixture + b'\n', root / 'bad'))
        assert not (root / 'bad').exists()
        reject(lambda: a.stage(files, strip, fixture, root / 'first'))
        reject(lambda: a.once(b'xx', b'x', b'y'))
        reject(lambda: a.once(b'xx', b'z', b'y'))
        assert (root / 'first/source-receipt.json').read_bytes() == (root / 'second/source-receipt.json').read_bytes()
    print('PASS exact A/B staging, reversible three-anchor patch, 9 rejected invalid inputs')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', type=Path, required=True)
    parser.add_argument('--platform', type=Path, required=True)
    args = parser.parse_args()
    test(a.read(args.baseline, a.BASE, a.BASE_TREE, a.PROJECT, a.PINS),
         a.read(args.platform, a.PLATFORM, a.PLATFORM_TREE, a.RENDERER, ['strip.hpp', 'strip_test.cpp']))
