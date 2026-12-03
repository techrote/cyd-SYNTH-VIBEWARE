"""Read-only wrapper payload parity. No execution or redistribution authorization."""
import argparse
import hashlib
import io
import json
import pathlib
import re
import stat
import struct
import unittest
import zipfile


def require(ok, msg):
    if not ok:
        raise ValueError(msg)


def index(z):
    files, seen, prefixes = {}, {}, {}
    for i in z.infolist():
        name = i.orig_filename.rstrip('/')
        parts = name.split('/')
        require(all(p and p not in ('.', '..') and not p.endswith((' ', '.'))
                    and not re.search(r'[\\:*?"<>|\x00-\x1f]', p)
                    and p.split('.')[0].upper() not in
                    {'CON', 'PRN', 'AUX', 'NUL', 'CONIN$', 'CONOUT$',
                     *(f'{a}{n}' for a in ('COM', 'LPT') for n in '123456789¹²³')}
                    for p in parts), 'unsafe path: ' + name)
        require(name.casefold() not in seen and not stat.S_ISLNK(i.external_attr >> 16),
                'alias/link: ' + name)
        seen[name.casefold()] = name
        for n in range(1, len(parts)+1):
            p = '/'.join(parts[:n])
            require(prefixes.setdefault(p.casefold(), p) == p, 'directory alias: ' + p)
        if not i.is_dir():
            files[name] = i
    for name in files:
        require(not any(p.startswith(name + '/') for p in prefixes.values()),
                'file/directory conflict: ' + name)
    return files


def subtree(files, root):
    prefix = root + '/' if root else ''
    return {p[len(prefix):]: i for p, i in files.items() if p.startswith(prefix)}


def digest(z, item):
    h = hashlib.sha256()
    with z.open(item) as stream:
        for block in iter(lambda: stream.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def pe64(z, item):
    with z.open(item) as f:
        hdr = f.read(64)
        if len(hdr) != 64 or hdr[:2] != b'MZ':
            return False
        off = struct.unpack_from('<I', hdr, 60)[0]
        if not 64 <= off <= min(item.file_size-26, 1 << 20):
            return False
        f.seek(off)
        h = f.read(26)
        return len(h) == 26 and h[:6] == b'PE\0\0\x64\x86' and h[24:26] == b'\x0b\x02'


def verify(z, originals, mappings, expected_labels):
    """originals: id->outer member; mappings: independently reviewed source/dest/launch map."""
    outer = index(z)
    ids = [str(m['id']) for m in mappings]
    require(len(ids) == len(set(ids)) and set(ids) == set(originals), 'artifact coverage')
    covered, launches, totals = set(), {}, {}
    for m in mappings:
        ident = str(m['id'])
        with zipfile.ZipFile(io.BytesIO(z.read(outer[originals[ident]]))) as original:
            ofiles = index(original)
            nested = m.get('nested_zip')
            data = original.read(ofiles[nested]) if nested else None
            source = zipfile.ZipFile(io.BytesIO(data)) if nested else original
            try:
                src = subtree(index(source), m.get('source_root', ''))
                root = m['destination_root']
                require(bool(root), 'empty destination')
                dst = subtree(outer, root)
                require(bool(src) and set(src) == set(dst), 'payload file set: ' + ident)
                dest = {root + '/' + p for p in dst}
                require(not (dest & covered) and not (dest & set(originals.values())), 'overlapping payload')
                covered.update(dest)
                for p in src:
                    require(digest(source, src[p]) == digest(z, dst[p]), 'payload byte mismatch: ' + p)
                totals[ident] = len(src)
                for label, path in m['launches'].items():
                    require(label not in launches and path in src and path.lower().endswith('.exe'), 'launch mapping: ' + label)
                    require(pe64(z, dst[path]), 'not x64 PE32+: ' + label)
                    target = root + '/' + path
                    require(target not in launches.values(), 'duplicate launch target')
                    launches[label] = target
            finally:
                if nested:
                    source.close()
    require(set(launches) == set(expected_labels) and len(expected_labels) == len(set(expected_labels)), 'instrument coverage')
    require(not {p for p in outer if p.lower().endswith(('.exe', '.dll'))} - covered, 'unmapped binary')
    return {'payload_files': sum(totals.values()), 'by_artifact': totals, 'launches': launches,
            'unmapped_files': sorted(set(outer)-covered-set(originals.values())),
            'scope': 'byte parity and PE headers only; launcher scripts and execution NOT RUN'}


def archive(entries):
    b = io.BytesIO()
    with zipfile.ZipFile(b, 'w') as z:
        for p, data in entries:
            z.writestr(p, data)
    return b.getvalue()


class Tests(unittest.TestCase):
    def fixture(self, fault=''):
        exe = b'MZ'+bytes(58)+struct.pack('<I', 64)+b'PE\0\0\x64\x86'+bytes(18)+b'\x0b\x02'
        if fault == 'pe': exe = b'not pe'
        payload = [('app.exe', exe), ('guide.txt', b'guide')]
        outer = [('original.zip', archive([('inner.zip', archive(payload))]))]
        outer += [('Payload/'+p, b'changed' if fault == 'byte' and p == 'guide.txt' else d)
                  for p,d in payload if not (fault == 'missing' and p == 'guide.txt')]
        if fault == 'extra': outer.append(('Payload/extra.txt', b'x'))
        if fault == 'binary': outer.append(('other.dll', b'x'))
        if fault == 'alias': outer.append(('payload/other.txt', b'x'))
        m = [{'id': '1', 'nested_zip': 'inner.zip', 'destination_root': 'Payload',
              'launches': {'A': 'guide.txt' if fault == 'launch' else 'app.exe'}}]
        with zipfile.ZipFile(io.BytesIO(archive(outer))) as z:
            return verify(z, {'1':'original.zip'}, [] if fault == 'coverage' else m,
                          ['A','B'] if fault == 'label' else ['A'])

    def test_valid(self):
        self.assertEqual(self.fixture()['payload_files'], 2)

    def test_negative(self):
        for fault in ('byte','missing','extra','binary','alias','pe','launch','coverage','label'):
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                self.fixture(fault)


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('wrapper', nargs='?')
    ap.add_argument('--pins')
    ap.add_argument('--mapping')
    ap.add_argument('--self-test', action='store_true')
    args = ap.parse_args()
    if args.self_test:
        unittest.main(argv=['qa072'], verbosity=2)
    else:
        from qa071_wrapper import verify as preflight
        require(args.wrapper and args.pins and args.mapping, 'wrapper, pins and reviewed mapping required')
        pins = json.loads(pathlib.Path(args.pins).read_text(encoding='utf-8'))
        m = json.loads(pathlib.Path(args.mapping).read_text(encoding='utf-8'))
        originals = preflight(args.wrapper, pins['wrapper_sha256'],
                              {str(x['id']):x['sha256'] for x in pins['originals']},
                              pins['files'], pins['bytes'])['originals']
        with zipfile.ZipFile(args.wrapper) as z:
            print(json.dumps(verify(z, originals, m['mappings'], m['expected_labels']), indent=2))
