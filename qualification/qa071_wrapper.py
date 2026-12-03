"""Independent read-only cumulative ZIP membership preflight; not launch/rights acceptance."""
import argparse, hashlib, io, json, pathlib, re, stat, tempfile, unittest, zipfile


def digest(stream):
    h = hashlib.sha256()
    for block in iter(lambda: stream.read(1024 * 1024), b''):
        h.update(block)
    return h.hexdigest()


def verify(path, expected, pins, count, size):
    if len(set(pins.values())) != len(pins) or not pins:
        raise ValueError('nonunique/empty independent pins')
    with open(path, 'rb') as raw:
        if raw.seek(0, 2) != size:
            raise ValueError('wrapper size mismatch')
        raw.seek(0)
        if digest(raw) != expected:
            raise ValueError('wrapper SHA256 mismatch')
        raw.seek(0)
        with zipfile.ZipFile(raw) as z:
            names, directories, files, found, other = set(), set(), set(), {}, []
            by_hash = {v: k for k, v in pins.items()}
            for info in z.infolist():
                name = info.orig_filename.rstrip('/')
                parts = name.split('/')
                if not name or any(not p or p in ('.', '..') or p.endswith((' ', '.')) or re.search(r'[\\:*?"<>|\x00-\x1f]', p) or p.split('.')[0].upper() in {'CON','PRN','AUX','NUL', *(f'COM{i}' for i in range(1,10)), *(f'LPT{i}' for i in range(1,10))} for p in parts):
                    raise ValueError('unsafe Windows ZIP path: '+repr(name))
                key = name.casefold()
                if key in names or stat.S_ISLNK(info.external_attr >> 16):
                    raise ValueError('alias or symbolic link: '+name)
                names.add(key)
                directories.update('/'.join(parts[:i]).casefold() for i in range(1,len(parts)))
                if info.is_dir():
                    directories.add(key)
                    continue
                files.add(key)
                if name.lower().endswith('.zip'):
                    with z.open(info) as member:
                        sha = digest(member)
                    if sha in by_hash:
                        ident = by_hash[sha]
                        if ident in found:
                            raise ValueError('duplicate original: '+ident)
                        found[ident] = name
                    else:
                        other.append(name)
            if files & directories:
                raise ValueError('file/directory path conflict')
            if len(files) != count:
                raise ValueError('wrapper file count mismatch')
            missing = sorted(set(pins)-set(found))
            if missing:
                raise ValueError('missing pinned originals: '+', '.join(missing))
            if z.testzip() is not None:
                raise ValueError('wrapper CRC mismatch')
    return {'scope':'wrapper identity/original membership only','originals':found,'other_zip_members':other,'files':count}


class Tests(unittest.TestCase):
    def run_case(self, members, pins=None, count=None, bad_hash=False):
        pins = pins if pins is not None else {'A': hashlib.sha256(b'A').hexdigest(), 'B': hashlib.sha256(b'B').hexdigest()}
        with tempfile.TemporaryDirectory(prefix='QA wrapper ') as d:
            p = pathlib.Path(d)/'owner.zip'
            with zipfile.ZipFile(p,'w') as z:
                for name, data in members:
                    z.writestr(name,data)
            with p.open('rb') as f:
                sha = digest(f)
            return verify(p, '0'*64 if bad_hash else sha, pins, len(members) if count is None else count, p.stat().st_size)
    def test_valid(self):
        self.assertEqual(set(self.run_case([('Original/A.zip',b'A'),('Original/B.zip',b'B'),('extra.zip',b'C')])['originals']),{'A','B'})
    def test_missing(self):
        with self.assertRaisesRegex(ValueError,'missing pinned'): self.run_case([('A.zip',b'A')])
    def test_substitution(self):
        with self.assertRaisesRegex(ValueError,'missing pinned'): self.run_case([('A.zip',b'A'),('B.zip',b'C')])
    def test_duplicate(self):
        with self.assertRaisesRegex(ValueError,'duplicate original'): self.run_case([('A.zip',b'A'),('B.zip',b'B'),('copy.zip',b'A')])
    def test_case_alias(self):
        with self.assertRaisesRegex(ValueError,'alias'): self.run_case([('A.zip',b'A'),('a.ZIP',b'B')])
    def test_path(self):
        for name in ['../A.zip','/A.zip','C:/A.zip','NUL.zip','A. /B.zip','a\\b.zip']:
            with self.subTest(name=name), self.assertRaisesRegex(ValueError,'unsafe'): self.run_case([(name,b'A')])
    def test_conflict(self):
        with self.assertRaisesRegex(ValueError,'conflict'): self.run_case([('A.zip',b'A'),('B.zip',b'B'),('A.zip/x',b'C')])
    def test_hash(self):
        with self.assertRaisesRegex(ValueError,'SHA256'): self.run_case([('A.zip',b'A')],bad_hash=True)
    def test_count(self):
        with self.assertRaisesRegex(ValueError,'count'): self.run_case([('A.zip',b'A'),('B.zip',b'B')],count=3)
    def test_duplicate_pins(self):
        with self.assertRaisesRegex(ValueError,'nonunique'): self.run_case([],pins={'A':'x','B':'x'})


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('wrapper',nargs='?')
    ap.add_argument('--pins',type=pathlib.Path)
    ap.add_argument('--self-test',action='store_true')
    args = ap.parse_args()
    if args.self_test:
        unittest.main(argv=['qa071'],verbosity=2)
    else:
        if not args.wrapper or not args.pins: ap.error('wrapper and --pins required')
        data = json.loads(args.pins.read_text(encoding='utf-8'))
        print(json.dumps(verify(args.wrapper,data['wrapper_sha256'],{str(x['id']):x['sha256'] for x in data['originals']},data['files'],data['bytes']),indent=2))
