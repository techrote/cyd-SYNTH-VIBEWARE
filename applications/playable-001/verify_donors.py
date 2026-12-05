"""Verify immutable donor identity in both HEAD and actual compiler inputs."""
from pathlib import Path
import re
import subprocess
import sys

MANIFEST = 'applications/playable-001/DONORS.txt'


def git(*args):
    return subprocess.check_output(['git', *args])


def verify():
    root = Path(git('rev-parse', '--show-toplevel').decode().strip())
    import os
    os.chdir(root)
    manifest = git('show', 'HEAD:' + MANIFEST)
    if Path(MANIFEST).read_bytes() != manifest:
        raise ValueError('DONORS.txt worktree bytes differ from HEAD (checkout conversion or edit)')
    rows = manifest.decode('ascii').splitlines()
    if not rows or not re.fullmatch(r'[0-9a-f]{40} [0-9a-f]{40}', rows[0]):
        raise ValueError('invalid donor commit/tree header')
    seen = set()
    for row in rows[1:]:
        expected, path = row.split(' ', 1)
        if (not re.fullmatch(r'[0-9a-f]{40}', expected)
                or not re.fullmatch(r'[A-Za-z0-9_./-]+', path)
                or path.startswith('/') or '..' in path.split('/') or path in seen):
            raise ValueError(f'invalid or repeated donor row: {row!r}')
        seen.add(path)
        committed = git('rev-parse', 'HEAD:' + path).decode().strip()
        raw = git('hash-object', '--no-filters', '--', path).decode().strip()
        if committed != expected or raw != expected:
            raise ValueError(f'{path}: expected={expected} HEAD={committed} raw={raw}')
        print(f'PASS {path} {expected}')
    if len(seen) != 14:
        raise ValueError(f'expected 14 donor inputs, got {len(seen)}')
    print(f'PASS: {len(seen)} exact HEAD and unfiltered worktree donor blobs')


if __name__ == '__main__':
    try:
        verify()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        sys.exit(f'donor verification FAILED: {exc}')
