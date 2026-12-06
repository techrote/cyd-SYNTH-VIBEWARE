"""In-memory live scene capture/morph regression through actual Player/Core dispatch."""
import importlib.util
import os
from pathlib import Path
import tempfile

os.environ.setdefault('SDL_VIDEODRIVER','dummy')
os.environ.setdefault('SDL_AUDIODRIVER','dummy')
HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('vibeware_player',HERE/'player.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
Core,Player=m.Core,m.Player

def touch(player,x,y,release=True):
    player.contact(True,x*2,y*2)
    if release: player.contact(False,0,0)

def main(library,media=None):
    with tempfile.TemporaryDirectory(prefix='vibeware scenes ') as td:
        root=Path(td);core=Core(library);player=None
        try:
            player=Player(core,root/'preset.json',root/'capture.wav')
            core.select(5);core.contact(0,0,0);core.poly_key(0,1);core.poly_key(4,1);core.poly_key(7,1)
            # Instrument -> MIX -> SYS -> XY -> SCN.
            for _ in range(4): touch(player,260,10)
            assert core.ui_page()==4
            samples0=core.status()[6]
            # Scene 1: ECHO, low-wet/feedback, dark tone.
            assert core.set_mix([90,2,20,10]) and core.set_poly([2,1,30,0,120])
            touch(player,65,65)
            # Scene 2: SPACE, high-wet/feedback, bright tone.
            assert core.set_mix([70,3,80,50]) and core.set_poly([2,1,90,0,120])
            touch(player,132,65)
            scene=core.scene();assert scene[0]==3
            touch(player,65,108);touch(player,132,151)
            # A endpoint.
            touch(player,14,200);assert core.mix()[:4]==[90,2,20,10] and core.poly()[2]==30
            # Midpoint: discrete mode crosses to B at 50; continuous controls interpolate.
            touch(player,160,200);mix=core.mix();assert mix[:4]==[80,3,50,30] and core.poly()[2]==60,mix
            # B endpoint.
            touch(player,306,200);assert core.mix()[:4]==[70,3,80,50] and core.poly()[2]==90
            assert core.status()[6]==samples0
            # Build a retained XY gesture, then prove scene morph takes exclusive macro ownership.
            touch(player,260,10)  # SCN -> instrument
            for _ in range(3): touch(player,260,10)  # -> XY
            assert core.ui_page()==3
            touch(player,110,38)
            for block in range(24):
                if block%8==0: touch(player,60+block*5,80+block)
                core.block(core.pcm)
            touch(player,110,38);g=core.gesture();assert g[0]==2 and g[1]>2
            glen=g[1];touch(player,260,10);assert core.ui_page()==4
            touch(player,160,200);g=core.gesture();assert g[0]==0 and g[1]==glen
            # Hold notes remain sounding/stereo through scene morphing.
            sounding=stereo=False
            for _ in range(120):
                core.block(core.pcm);sounding|=any(core.pcm);stereo|=any(core.pcm[i]!=core.pcm[i+1] for i in range(0,256,2))
            assert sounding and stereo
            # Gesture playback is retained but stopped by first scene-morph takeover.
            for _ in range(1): pass
            # Invalid scene 4 cannot be selected as A/B and must not mutate state.
            before=core.scene();touch(player,266,108);after=core.scene();assert after[1]==before[1]
            if media:
                out=Path(media);out.mkdir(parents=True,exist_ok=True);core.frame(core.rgb)
                rgb=bytearray()
                for v in core.rgb:rgb.extend(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
                (out/'live-scenes.ppm').write_bytes(b'P6\n320 240\n255\n'+rgb)
            print('Live scenes PASS: CAP1/2, A/B, 0/50/100 morph exact, held POLYPHASE stereo, zero control sample advance')
        finally:
            if player:player.close()
            core.close()

if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');p.add_argument('--media');a=p.parse_args();main(a.library,a.media)
