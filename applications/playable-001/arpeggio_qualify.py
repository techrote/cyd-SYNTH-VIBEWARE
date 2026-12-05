"""Actual native POLYPHASE arpeggiator auditions and deterministic gate witness."""
import argparse
import hashlib
import json
from pathlib import Path
import wave
from player import Core
from qualify import frame

CASES=((0,1,90,0),(1,1,180,3),(2,2,120,0),(3,2,200,1),(4,3,110,2),(5,3,220,3))


def audition(library, patch, mode, bpm, effect, output=None):
    c=Core(library)
    try:
        c.select(5); c.contact(0,0,0)
        assert c.set_poly([patch,0,68,mode,bpm])
        assert c.set_mix([88,effect,52,32])
        saved=c.document(); assert saved['version']==4 and c.restore_document(saved) and c.document()==saved
        # Eight held scale notes; arpeggiator must reduce them to one gated voice.
        notes=(0,2,4,5,7,9,11,13)
        for n in notes: c.poly_key(n,1)
        audio=bytearray(); gate_steps=[]; prior=-1; peak=nonzero=different=0; gaps=0; max_voices=0
        for block in range(1500):  # 8 s
            c.block(c.pcm); p=c.poly(); gate=p[3]
            max_voices=max(max_voices,p[5])
            if gate==0: gaps+=1
            elif gate!=prior: gate_steps.append(gate)
            prior=gate
            audio.extend(bytes(c.pcm))
            for i in range(0,256,2):
                a,b=c.pcm[i:i+2];peak=max(peak,abs(a),abs(b));nonzero+=bool(a or b);different+=a!=b
            if block==900 and output: frame(c,output/f'ARP-{patch}-{mode}-{bpm}.ppm')
        assert len(gate_steps)>=4 and gaps>10 and max_voices<=4 and 0<peak<32767 and nonzero>10000
        if effect: assert different>100
        else: assert different==0
        for n in notes: c.poly_key(n,0)
        c.cancel()
        for _ in range(96): c.block(c.pcm); assert not any(c.pcm)
        if output:
            with wave.open(str(output/f'ARP-{patch}-{mode}-{bpm}.wav'),'wb') as w:
                w.setparams((2,2,24000,0,'NONE','not compressed'));w.writeframes(audio)
        return {'patch':patch,'mode':mode,'bpm':bpm,'effect':effect,'frames':1500*128,'peak':peak,'nonzero_frames':nonzero,
                'stereo_difference_frames':different,'gate_transitions':gate_steps[:24],'gate_gaps':gaps,'max_active_voices':max_voices,
                'sha256':hashlib.sha256(audio).hexdigest()}
    finally: c.close()


def main():
    p=argparse.ArgumentParser();p.add_argument('library');p.add_argument('output');a=p.parse_args();out=Path(a.output);out.mkdir(parents=True,exist_ok=True)
    rows=[]
    for case in CASES:
        first=audition(a.library,*case,out);second=audition(a.library,*case);assert first==second;rows.append(first)
    receipt={'auditions':rows,'step':'sample-clocked sixteenth-note target with 128-sample block application; gate 75%',
             'scope':'actual native PHASESPACE voices through POLYPHASE; no MIDI, hardware, audible endpoint or hard-real-time claim'}
    (out/'arpeggio-receipt.json').write_text(json.dumps(receipt,indent=2));print(json.dumps(receipt,indent=2))

if __name__=='__main__': main()
