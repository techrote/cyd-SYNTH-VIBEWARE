import unittest
from triage import classify

BASE = '''40081000 <f>:
40081000: 123456 l32r a8, 40080484 <pool> (4000c44c <memset>)
40081003: 0008e0 callx8 a8
40081006: f01d retw.n'''
AUDIT = 'REVIEW 40081003 f: callx8 a8'
SYMS = '4000c44c 0000004c A memset'

class Tests(unittest.TestCase):
    def test_positive(self):
        r, = classify(BASE, AUDIT, SYMS)
        self.assertEqual(r['candidate_symbol'], 'memset')
        self.assertEqual(r['disposition'], 'UNRESOLVED')
    def test_negative_controls(self):
        cases = [(BASE.replace('l32r a8', 'l32r a9'), SYMS),
                 (BASE.replace('40080484', '400d0484'), SYMS),
                 (BASE, SYMS.replace(' A ', ' T ')),
                 (BASE, SYMS.replace('4000c44c', '4000c44d')),
                 (BASE+'\n40081008: 123456 j 40081003 <f+0x3>', SYMS),
                 (BASE.replace('40081000:','40080fff:'), SYMS)]
        for d,s in cases:
            with self.subTest(d=d,s=s):
                r, = classify(d,AUDIT,s)
                self.assertNotIn('candidate_symbol',r)
                self.assertEqual(r['disposition'],'UNRESOLVED')
    def test_overlap(self):
        r, = classify(BASE+'\n40081008: 123456 j 40081001 <f+0x1>',AUDIT,SYMS)
        self.assertEqual(r['interior_branch_targets'],['40081001'])
        self.assertEqual(r['disposition'],'UNRESOLVED')
    def test_duplicate_names(self):
        d = BASE+'\n40082000 <f>:\n40082000: f01d retw.n'
        r, = classify(d,AUDIT,SYMS)
        self.assertEqual(r['candidate_symbol'],'memset')
    def test_bad_review(self):
        for a in (AUDIT.replace('a8','a9'), AUDIT+'\n'+AUDIT, 'REVIEW invalid'):
            with self.assertRaises(ValueError): classify(BASE,a,SYMS)

if __name__ == '__main__': unittest.main()
