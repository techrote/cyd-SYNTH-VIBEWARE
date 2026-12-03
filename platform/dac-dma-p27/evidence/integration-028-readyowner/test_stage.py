import base64, io, json, pathlib, tarfile, tempfile, unittest
from stage import BASE, blob, digest, materialize

class StageTest(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(); self.addCleanup(self.temp.cleanup)
        self.root=pathlib.Path(self.temp.name); self.source=self.root/'source'; self.source.mkdir(); (self.source/'blobs').mkdir(); self.dest=self.root/'stages with spaces'
        self.payload={f'main/{i}.hpp':f'// source {i}\n'.encode() for i in range(19)}
        self.missing=blob(self.payload['main/0.hpp']); self.direct=blob(self.payload['main/1.hpp'])
        for k,v in self.payload.items():
            if blob(v)!=self.missing: (self.source/'blobs'/blob(v)).write_bytes(v)
        stream=io.BytesIO()
        with tarfile.open(fileobj=stream,mode='w:xz') as t:
            b=self.payload['main/0.hpp']; info=tarfile.TarInfo('some/overlay/file');info.size=len(b);t.addfile(info,io.BytesIO(b))
        raw=stream.getvalue(); self.overlay_digest=digest(raw); (self.source/'overlay.tar.xz.b64').write_bytes(base64.b64encode(raw))
        self.manifests={}
        for rows in (4,8):
            raw=json.dumps({'base':BASE,'rows':rows,'files':{k:blob(v) for k,v in self.payload.items()}}).encode(); (self.source/f'manifest-{rows}.json').write_bytes(raw); self.manifests[rows]=digest(raw)
    def run_stage(self): return materialize(self.source,self.dest,self.manifests,self.overlay_digest)
    def test_actual_assembly(self):
        o=self.run_stage(); self.assertEqual(o[self.missing],'overlay');self.assertEqual(o[self.direct],'direct')
        for rows in (4,8):
            for k,v in self.payload.items(): self.assertEqual((self.dest/f'rows{rows}'/k).read_bytes(),v)
        self.assertFalse(json.loads((self.dest/'transport-receipt.json').read_text())['original_archive_admitted'])
    def test_no_overwrite(self):
        self.dest.mkdir(); self.assertRaisesRegex(ValueError,'already exists',self.run_stage)
    def test_bad_direct(self):
        (self.source/'blobs'/self.direct).write_bytes(b'bad'); self.assertRaisesRegex(ValueError,'local blob digest mismatch',self.run_stage);self.assertFalse(self.dest.exists())
    def test_missing_direct(self):
        (self.source/'blobs'/self.direct).unlink(); self.assertRaisesRegex(ValueError,'missing exact blob',self.run_stage);self.assertFalse(self.dest.exists())
    def test_bad_manifest(self):
        (self.source/'manifest-8.json').write_bytes(b'{}'); self.assertRaisesRegex(ValueError,'manifest digest mismatch',self.run_stage);self.assertFalse(self.dest.exists())
    def test_bad_overlay(self):
        (self.source/'overlay.tar.xz.b64').write_bytes(base64.b64encode(b'bad')); self.assertRaisesRegex(ValueError,'overlay digest mismatch',self.run_stage);self.assertFalse(self.dest.exists())
if __name__=='__main__': unittest.main(verbosity=2)
