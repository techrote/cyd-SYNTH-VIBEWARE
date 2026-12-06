"""Live shared-FX XY surface and control-ownership regression."""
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


def main(library, media=None):
    with tempfile.TemporaryDirectory(prefix='vibeware xy ') as td:
        root=Path(td);core=Core(library);player=None
        try:
            player=Player(core,root/'preset.json',root/'capture.wav')
            core.select(5);core.contact(0,0,0);core.poly_key(0,1);core.poly_key(4,1)
            player.fill()
            # Instrument -> MIX -> SYSTEM -> XY, preserving held keyboard voices.
            for _ in range(3): touch(player,260,10)
            assert core.ui_page()==3
            touch(player,190,198);assert core.mix()[1]==2
            before=core.mix()[:4]
            player.contact(True,80*2,120*2);player.contact(True,280*2,70*2)
            mid=core.mix()[:4];assert mid[2]>before[2] and mid[3]>before[3]
            # XY ownership survives a drag over the mode buttons: no mode retarget.
            player.contact(True,40*2,198*2);owned=core.mix()[:4];assert owned[1]==2
            player.contact(False,0,0)
            # Effect-button ownership survives a drag into the XY pad: wet/fb freeze.
            touch(player,265,198,False);button=core.mix()[:4]
            player.contact(True,30*2,60*2);assert core.mix()[1]==3 and core.mix()[2:4]==button[2:4]
            player.contact(False,0,0)
            # Preset strip is available on the performance surface too.
            touch(player,55,230);assert player.slot==1
            sounding=stereo=False
            for _ in range(80):
                core.block(core.pcm);sounding|=any(core.pcm);stereo|=any(core.pcm[i]!=core.pcm[i+1] for i in range(0,256,2))
            assert sounding and stereo
            if media:
                out=Path(media);out.mkdir(parents=True,exist_ok=True);core.frame(core.rgb)
                rgb=bytearray()
                for v in core.rgb: rgb.extend(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
                (out/'performance-xy.ppm').write_bytes(b'P6\n320 240\n255\n'+rgb)
            print(f'FX XY PASS: mode={core.mix()[1]} wet={core.mix()[2]} feedback={core.mix()[3]} slot={player.slot+1}, held POLYPHASE stereo sounding')
        finally:
            if player: player.close()
            core.close()


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');p.add_argument('--media');a=p.parse_args();main(a.library,a.media)
