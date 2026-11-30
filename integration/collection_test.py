import io
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile

from collection import load_outer, read_zip, sha, verify


def zipdata(entries):
    data = io.BytesIO()
    with ZipFile(data, 'w') as archive:
        for name, payload in entries:
            archive.writestr(name, payload)
    return data.getvalue()


class CollectionTests(unittest.TestCase):
    def test_zip_inventory(self):
        self.assertEqual(read_zip(zipdata([('media/a', b'a'), ('media/b', b'b')])),
                         {'media/a': b'a', 'media/b': b'b'})
        for entries in [[('../escape', b'a')], [('Media/a', b'a'), ('media/b', b'b')],
                        [('a', b'a'), ('a/b', b'b')], [('NUL.txt', b'a')]]:
            with self.subTest(entries=entries), self.assertRaises(ValueError):
                read_zip(zipdata(entries))

    def test_manifest(self):
        files = {'a': b'a', 'sum': (sha(b'a') + '  a\n').encode()}
        self.assertEqual(verify(files, 'sum'), 1)
        for bad in [dict(files, extra=b'x'), dict(files, a=b'x'),
                    dict(files, sum=files['sum'] * 2)]:
            with self.subTest(bad=bad), self.assertRaises(ValueError):
                verify(bad, 'sum')
        self.assertEqual(verify(dict(files, sum=(sha(b'a') + ' a\n').encode()),
                                'sum', single=True), 1)
        dot = dict(files, sum=(sha(b'a') + ' *./a\n').encode())
        self.assertEqual(verify(dot, 'sum', dot=True), 1)
        with self.assertRaises(ValueError):
            verify(dot, 'sum')
        with self.assertRaises(ValueError):
            verify(dict(dot, sum=dot['sum'] + files['sum']), 'sum', dot=True)

    def test_pinned_outer(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            payload = zipdata([('a', b'a')])
            (root / 'github-actions-artifact-1.zip').write_bytes(payload)
            self.assertEqual(load_outer(root, {'artifact': 1, 'sha256': sha(payload)}), {'a': b'a'})
            with self.assertRaises(ValueError):
                load_outer(root, {'artifact': 1, 'sha256': '0' * 64})

    def test_phosphor_outer_wrapper(self):
        name = 'PHOSPHOR Windows.zip'
        payload = zipdata([(name, b'inner')])
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / 'github-actions-artifact-1.zip').write_bytes(payload)
            pin = {'artifact': 1, 'sha256': sha(payload), 'zip': name}
            self.assertEqual(load_outer(root, pin), {name: b'inner'})
            with self.assertRaises(ValueError):
                load_outer(root, dict(pin, zip='other.zip'))
        with self.assertRaises(ValueError):
            read_zip(payload)
        for invalid in ('../' + name, 'dir/' + name, name + '/',
                        'other file.zip', name.lower(), name + ' '):
            with self.subTest(invalid=invalid), self.assertRaises(ValueError):
                read_zip(zipdata([(invalid, b'a')]), phosphor_outer=True)
        with self.assertRaises(ValueError):
            read_zip(zipdata([(name, b'a'), (name, b'b')]), phosphor_outer=True)


if __name__ == '__main__':
    unittest.main()
