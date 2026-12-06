"""Fixed-memory XY gesture looper regression and deterministic audition."""
import hashlib
import importlib.util
import os
from pathlib import Path
import tempfile
import wave

os.environ.setdefault('SDL_VIDEODRIVER','dummy')
os.environ.setdefault('SDL_AUDIODRIVER','dummy')
HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('vibeware_player',HERE/'player.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
Core,Player=m.Core,m.Player

def touch(player,x,y,release=True):
    player.contact(True,x*2,y*2)
    if release: player.contact(False,0,0)

def run(library, output=None):
    with tempfile.TemporaryDirectory(prefix='vibeware gesture ') as td:
        root=Path(td);core=Core(library);player=None
        try:
            player=Player(core,root/'preset.json',root/'capture.wav')
            core.select(5);core.contact(0,0,0);core.set_poly([3,1,68,0,120]);core.poly_key(0,1);core.poly_key(4,1);core.poly_key(7,1)
            core.set_mix([88,3,30,20])
            for _ in range(3): touch(player,260,10)
            assert core.ui_page()==3
            # REC, draw a repeatable diamond for 128 blocks, then REC closes to PLAY.
            touch(player,110,38);assert core.gesture()[0]==1
            points=((55,120),(160,65),(270,120),(160,165))
            audio=bytearray()
            for block in range(128):
                if block%16==0:
                    x,y=points[(block//16)%4];touch(player,x,y)
                core.block(core.pcm);audio.extend(bytes(core.pcm))
            touch(player,110,38);g=core.gesture();assert g[0]==2 and 30<=g[1]<=40 and g[3:5]==[256,4]
            length=g[1]
            sequence=[];sounding=stereo=False
            for block in range(length*8):
                core.block(core.pcm);audio.extend(bytes(core.pcm));mix=core.mix();sequence.append((mix[2],mix[3]))
                sounding|=any(core.pcm);stereo|=any(core.pcm[i]!=core.pcm[i+1] for i in range(0,256,2))
            assert sounding and stereo and len(set(sequence))>20
            cycle=length*4
            assert sequence[:cycle]==sequence[cycle:cycle*2]
            # Manual pad gesture stops playback but retains recorded loop; PLAY restarts it.
            touch(player,90,90);assert core.gesture()[0]==0 and core.gesture()[1]==length
            touch(player,190,38);assert core.gesture()[0]==2
            core.cancel();assert core.gesture()[0]==0 and core.gesture()[1]==length
            if output:
                out=Path(output);out.mkdir(parents=True,exist_ok=True)
                with wave.open(str(out/'FX-GESTURE-LOOP.wav'),'wb') as w:
                    w.setparams((2,2,24000,0,'NONE','not compressed'));w.writeframes(audio)
                core.frame(core.rgb);rgb=bytearray()
                for v in core.rgb: rgb.extend(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
                (out/'fx-gesture-loop.ppm').write_bytes(b'P6\n320 240\n255\n'+rgb)
            result=(length,hashlib.sha256(audio).hexdigest(),hashlib.sha256(bytes(str(sequence),'ascii')).hexdigest())
            print(f'FX gesture loop PASS: points={length}, stride=4, duration={length*4*128/24000:.3f}s, deterministic cycle, held POLYPHASE stereo')
            return result
        finally:
            if player: player.close()
            core.close()

def main(library, output=None):
    a=run(library,output);b=run(library);assert a==b

if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');p.add_argument('--media');a=p.parse_args();main(a.library,a.media)
