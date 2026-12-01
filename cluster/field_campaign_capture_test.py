import json
import tempfile
import unittest
from pathlib import Path

from bench_capture import HISTOGRAMS
from field_campaign_capture import compare_campaign, main, read_campaign, sha


def fixture(nodes=0, remote=0, audio=0, delay=2, bad=False, outage=False, complete=True):
    rows = [f'bench begin schema=2 nodes={nodes} remote={remote} audio={audio} count=64 steps=64 particles=1024']
    count = 64 if complete else 20
    rows += [f'bench sample seed={i} us={i*delay} grid={i+int(bad):08x} remote={2*remote if not outage or i<20 else 0}' for i in range(1, count+1)]
    rows += [f'bench hist name={n} counts='+','.join(['64']+['0']*23) for n in sorted(HISTOGRAMS)]
    rows += [f'bench peer slot={slot} sent=64 retry=0 remote=64 local=0 busy=0' for slot in range(nodes)]
    reason = 'complete' if complete else 'stopped'
    rows.append(f'bench end reason={reason} count={count} elapsed_us=16000000 frames=100 audio_blocks={audio*3000} audio_errors=0 heap_min_sample=10000 tx_fail=0 rx_drop=0 rx_reject=0')
    return '\n'.join(rows)+'\n'


class CampaignTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.path = self.root/'campaign.json'
        self.out = self.root/'out.json'
        self.doc = {'schema': 1, 'board': 'CYD test', 'firmware_sha256': 'a'*64, 'arms': []}
        self.workers = [{'kind': k, 'board': k+' test', 'firmware_sha256': d*64} for k, d in [('s3','b'),('c3','c')]]

    def arm(self, label, topology, workers=(), audio='visual', **kw):
        p = self.root/(label+'.log')
        p.write_text(fixture(len(workers), int(topology in ('offload','outage')), int(audio=='audio'), **kw))
        self.doc['arms'].append({'label': label, 'log': p.name, 'audio': audio, 'topology': topology,
                                 'workers': list(workers), 'outage_slot': 1 if topology=='outage' else None})

    def read(self):
        self.path.write_text(json.dumps(self.doc))
        return read_campaign(self.path)

    def test_campaign(self):
        self.arm('local','radio-off',delay=4)
        self.arm('configured','radio-local',self.workers,delay=5)
        self.arm('mixed','offload',self.workers)
        self.arm('outage','outage',self.workers,delay=6,outage=True)
        self.arm('audio-local','radio-off',audio='audio',delay=8)
        self.arm('audio-s3','offload',self.workers[:1],audio='audio',delay=4)
        _, identity, runs = self.read()
        self.assertEqual(identity,sha(self.path.read_bytes()))
        results = compare_campaign(runs)
        self.assertTrue(all(r['complete_digest_agreement'] for r in results))
        self.assertEqual([c['reference'] for c in results[3]['comparisons']],['local','configured','mixed'])
        self.assertEqual(results[2]['comparisons'][0]['reference_over_arm_batch_latency']['p95'],2)
        self.assertEqual(results[5]['radio_off_references'],['audio-local'])
        self.assertEqual(runs[3]['benchmark']['remote_cohorts'],38)
        self.assertEqual(main([str(self.path),'--out',str(self.out)]),0)
        before = self.out.read_bytes()
        self.assertEqual(main([str(self.path),'--out',str(self.out)]),2)
        self.assertEqual(self.out.read_bytes(),before)

    def test_adverse(self):
        self.arm('local','radio-off')
        self.arm('bad','offload',self.workers,bad=True)
        self.arm('stopped','offload',self.workers,complete=False)
        self.arm('unmatched','offload',self.workers,audio='audio')
        _, _, runs = self.read()
        rows = compare_campaign(runs)
        self.assertEqual([r['complete_digest_agreement'] for r in rows],[True,False,False,False])
        self.assertEqual(main([str(self.path),'--out',str(self.out)]),2)
        self.assertTrue(self.out.exists())
        self.assertEqual(rows[1]['comparisons'],[])

    def test_duplicate_keys_at_every_level(self):
        self.arm('local','radio-off')
        self.arm('mixed','offload',self.workers)
        raw = json.dumps(self.doc)
        for old, replacement in (
            ('"schema": 1', '"schema": 0, "schema": 1'),
            ('"board": "CYD test"', '"board": "wrong", "board": "CYD test"'),
            ('"label": "mixed"', '"label": "wrong", "label": "mixed"'),
            ('"board": "s3 test"', '"board": "wrong", "board": "s3 test"'),
            ('"kind": "s3"', r'"k\u0069nd": "c3", "kind": "s3"'),
        ):
            with self.subTest(key=old):
                self.assertIn(old, raw)
                self.path.write_text(raw.replace(old, replacement, 1))
                with self.assertRaisesRegex(ValueError, 'duplicate manifest key'):
                    read_campaign(self.path)
                self.assertEqual(main([str(self.path),'--out',str(self.out)]),2)
                self.assertFalse(self.out.exists())

    def test_provenance_rejections(self):
        self.arm('local','radio-off')
        self.arm('mixed','offload',self.workers)
        original = json.dumps(self.doc)
        changes = [lambda a: a.update(audio='audio'), lambda a: a.update(topology='radio-local'),
                   lambda a: a.update(workers=[]), lambda a: a.update(outage_slot=1),
                   lambda a: a.update(log='local.log'), lambda a: a.update(label='local'),
                   lambda a: a['workers'][0].update(firmware_sha256='bad'),
                   lambda a: a.update(extra='not allowed')]
        for change in changes:
            self.doc = json.loads(original)
            change(self.doc['arms'][1])
            with self.subTest(arm=self.doc['arms'][1]), self.assertRaises(ValueError):
                self.read()
        self.doc = json.loads(original)
        log = self.root/'mixed.log'
        log.write_text(log.read_text()*2)
        with self.assertRaises(ValueError):
            self.read()


if __name__ == '__main__':
    unittest.main()
