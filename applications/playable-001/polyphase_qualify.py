"""Real native eight-voice audition and integration regression."""
import argparse
import hashlib
import json
from pathlib import Path
import wave
from player import Core, valid_poly, valid_poly_v3
from qualify import frame


def audition(library, patch, output=None):
    c=Core(library)
    try:
        c.select(5); c.contact(0,0,0)
        assert c.set_poly([patch,1,65,0,120])
        assert c.set_mix([90,3 if patch%2 else 0,50,35])
        saved=c.document(); assert c.restore_document(saved) and c.document()==saved
        for bad in ([6,0,0,0,120],[0,4,0,0,120],[0,0,101,0,120],[0,0,55,4,120],[0,0,55,0,59],[False,0,0,0,120],None):
            assert not valid_poly(bad) and not c.restore_document(dict(saved,poly=bad)) and c.document()==saved
        v2={'version':2,'core':saved['core'],'mix':saved['mix']}
        assert c.restore_document(v2) and c.poly()[:3]==[0,0,55] and c.poly()[7:9]==[0,120]
        v3={'version':3,'core':saved['core'],'mix':saved['mix'],'poly':saved['poly'][:3]}
        assert valid_poly_v3(v3['poly']) and c.restore_document(v3) and c.poly()[7:9]==[0,120]
        assert c.restore_document(saved)
        audio=bytearray(); peak=0; nonzero=0; different=0; max_voices=0
        progression=((0,2,4,7),(3,5,7,10),(4,6,8,11),(1,3,5,8),(0,2,4,6,7,9,11,13))
        for block in range(1125):
            if block%187==0 and block<935:
                for n in range(18): c.poly_key(n,0)
                for n in progression[block//187]: c.poly_key(n,1)
            if block==935:
                for n in range(18): c.poly_key(n,0)
            c.block(c.pcm); audio.extend(bytes(c.pcm))
            max_voices=max(max_voices,c.poly()[5])
            for i in range(0,256,2):
                a,b=c.pcm[i:i+2]; peak=max(peak,abs(a),abs(b)); nonzero+=bool(a or b); different+=a!=b
            if block==800 and output: frame(c,output/f'POLYPHASE-{patch}.ppm')
        assert max_voices==8 and 0<peak<=20800 and nonzero>10000
        assert (different>100) if patch%2 else (different==0)
        c.poly_key(0,1); c.block(c.pcm); c.cancel(); c.poly_key(0,1)
        for _ in range(96): c.block(c.pcm); assert not any(c.pcm)
        c.poly_key(0,0); c.poly_key(0,1)
        for _ in range(10): c.block(c.pcm)
        assert any(c.pcm)
        if output:
            with wave.open(str(output/f'POLYPHASE-{patch}.wav'),'wb') as w:
                w.setparams((2,2,24000,0,'NONE','not compressed')); w.writeframes(audio)
        return {'patch':patch,'frames':1125*128,'peak':peak,'sounding_frames':nonzero,'stereo_difference_frames':different,'max_voices':max_voices,'sha256':hashlib.sha256(audio).hexdigest()}
    finally: c.close()


def main():
    p=argparse.ArgumentParser();p.add_argument('library');p.add_argument('output');a=p.parse_args();out=Path(a.output);out.mkdir(parents=True,exist_ok=True)
    rows=[]
    for i in range(6):
        first=audition(a.library,i,out);assert first==audition(a.library,i);rows.append(first)
    receipt={'auditions':rows,'scope':'actual eight-voice native phase donor PCM; no physical, endpoint or real-time claim'}
    (out/'polyphase-receipt.json').write_text(json.dumps(receipt,indent=2));print(json.dumps(receipt,indent=2))

if __name__=='__main__': main()
