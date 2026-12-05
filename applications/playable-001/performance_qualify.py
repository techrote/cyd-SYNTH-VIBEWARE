"""Actual integrated performance effects, versioned presets, and native mixer media."""
import argparse
import hashlib
import json
from pathlib import Path
import wave
from player import Core, NAMES, valid_mix
from qualify import touch, frame


def one(lib, instrument, effect, output=None):
    core=Core(lib)
    try:
        core.select(instrument); core.contact(0,0,0)
        assert core.set_mix([80,effect,65,45])
        saved=core.document(); assert core.restore_document(saved) and core.document()==saved
        for invalid in ([101,effect,65,45],[80,4,65,45],[80,effect,True,45],[80,effect,65,61]):
            assert not valid_mix(invalid) and not core.restore_document(dict(saved,mix=invalid)) and core.document()==saved
        if instrument==3: core.select(instrument)
        audio=bytearray(); different=0; peak=0; sounding=0
        for k in range(750):
            if instrument==1:
                if k==0: touch(core,25,220)
                elif k==1: touch(core,0,0,False)
                elif k in (90,210,330): touch(core,140+k%80,80)
                elif k in (91,211,331): touch(core,0,0,False)
            elif k<560: touch(core,40+(k*3)%(170 if instrument==4 else 240),35+k//5%120)
            elif k==560: touch(core,0,0,False)
            core.block(core.pcm); audio.extend(bytes(core.pcm))
            for j in range(0,256,2):
                a,b=core.pcm[j:j+2]; different+=a!=b;sounding+=bool(a or b);peak=max(peak,abs(a),abs(b))
            if k==300 and output:
                frame(core,output/f'{NAMES[instrument]}-FX{effect}.ppm')
        assert different>100 and sounding>100 and 0<peak<32767,(instrument,effect,different,sounding,peak)
        core.cancel(); touch(core,160,100)
        for _ in range(96): core.block(core.pcm); assert not any(core.pcm)
        touch(core,0,0,False);core.block(core.pcm);assert not any(core.pcm)
        assert core.restore_document(saved['core']) and core.mix()[:4]==[100,0,35,35]
        if output:
            with wave.open(str(output/f'{NAMES[instrument]}-FX{effect}.wav'),'wb') as wav:
                wav.setparams((2,2,24000,0,'NONE','not compressed'));wav.writeframes(audio)
        return {'instrument':NAMES[instrument],'effect':effect,'frames':750*128,'different_channel_frames':different,'sounding_frames':sounding,'peak':peak,'sha256':hashlib.sha256(audio).hexdigest()}
    finally: core.close()


def main():
    parser=argparse.ArgumentParser();parser.add_argument('library');parser.add_argument('output');args=parser.parse_args();out=Path(args.output);out.mkdir(parents=True,exist_ok=True)
    rows=[]
    for i in range(5):
        for effect in range(1,4):
            a=one(args.library,i,effect,out);b=one(args.library,i,effect);assert a==b;rows.append(a)
    core=Core(args.library)
    try:
        core.select(1);core.contact(0,0,0);touch(core,25,220);core.block(core.pcm);touch(core,0,0,False)
        core.contact(1,260,10);core.contact(0,0,0);assert core.mix()[4]
        core.contact(1,250,68);core.contact(0,0,0);assert core.mix()[1]==3
        core.contact(1,233,111);core.contact(0,0,0);assert core.mix()[0]==75
        core.contact(1,204,156);core.contact(0,0,0);assert core.mix()[2]==65
        core.contact(1,233,200);core.contact(0,0,0);assert core.mix()[3]==45
        for _ in range(50): core.block(core.pcm)
        frame(core,out/'performance-mixer.ppm');assert core.mix()[:4]==[75,3,65,45]
        core.contact(1,300,10);core.contact(0,0,0);core.block(core.pcm);assert not any(core.pcm)
        frame(core,out/'performance-panic.ppm')
    finally: core.close()
    receipt={'auditions':rows,'default_dry_preservation':'separate qualify.py receipt','scope':'actual native digital stereo PCM, no physical or audible endpoint claim'}
    (out/'performance-receipt.json').write_text(json.dumps(receipt,indent=2));print(json.dumps(receipt,indent=2))


if __name__=='__main__': main()
