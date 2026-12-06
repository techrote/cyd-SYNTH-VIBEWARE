"""Tempo-relative gesture length and visible path/playhead qualification."""
import importlib.util
import math
import os
from pathlib import Path
import tempfile

os.environ.setdefault('SDL_VIDEODRIVER','dummy')
os.environ.setdefault('SDL_AUDIODRIVER','dummy')
HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('vibeware_player',HERE/'player.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
Core,Player=m.Core,m.Player

def touch(player,x,y):
    player.contact(True,x*2,y*2);player.contact(False,0,0)

def run_case(library,bpm,beats,cycles,media=None):
    with tempfile.TemporaryDirectory(prefix='vibeware gesture sync ') as td:
        root=Path(td);core=Core(library);player=None
        try:
            player=Player(core,root/'preset.json',root/'capture.wav')
            core.select(5);core.contact(0,0,0);assert core.set_poly([2,1,65,0,bpm]);core.poly_key(0,1);core.poly_key(4,1)
            core.set_mix([90,3,25,15])
            for _ in range(3):touch(player,260,10)
            for _ in range(cycles):touch(player,50,38)
            g=core.gesture();assert g[5]==beats
            touch(player,110,38);assert core.gesture()[0]==1
            blocks=0
            while core.gesture()[0]==1 and blocks<1100:
                if blocks%12==0:
                    x=40+(blocks*17)%240;y=60+(blocks*11)%100;touch(player,x,y)
                core.block(core.pcm);blocks+=1
            g=core.gesture();expected=math.ceil(24000*60*beats/(bpm*128*4))
            assert g[0]==2 and g[1]==expected and g[6]==expected and g[7]==beats and g[8]==bpm and g[1]<=256,(bpm,beats,g,expected)
            error=abs(g[1]*4*128-24000*60*beats/bpm);assert error<512
            core.frame(core.rgb);path_hash=hash(bytes(core.rgb))
            # Playhead must advance and raster must change while the loop plays.
            p0=g[2]
            for _ in range(9):core.block(core.pcm)
            g2=core.gesture();core.frame(core.rgb);assert g2[2]!=p0 and hash(bytes(core.rgb))!=path_hash
            if media:
                out=Path(media);out.mkdir(parents=True,exist_ok=True)
                rgb=bytearray()
                for v in core.rgb:rgb.extend(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
                (out/f'gesture-sync-{beats}beat-{bpm}.ppm').write_bytes(b'P6\n320 240\n255\n'+rgb)
            return expected,error
        finally:
            if player:player.close()
            core.close()

def main(library,media=None):
    rows=[]
    for bpm,beats,cycles in ((60,1,1),(137,2,2),(60,4,3),(240,4,3)):
        rows.append((bpm,beats,*run_case(library,bpm,beats,cycles,media)))
    with tempfile.TemporaryDirectory(prefix='vibeware gesture metadata ') as td:
        core=Core(library);player=None
        try:
            player=Player(core,Path(td)/'preset.json',Path(td)/'capture.wav')
            core.select(5);core.contact(0,0,0);assert core.set_poly([2,1,65,0,120])
            for _ in range(3):touch(player,260,10)
            touch(player,50,38);touch(player,110,38)
            while core.gesture()[0]==1: core.block(core.pcm)
            g1=core.gesture();assert g1[7]==1 and g1[5]==1 and g1[8]==120
            touch(player,190,38);assert core.gesture()[0]==0
            touch(player,50,38);g2=core.gesture();assert g2[5]==2 and g2[7]==1 and g2[8]==120
            touch(player,190,38);g3=core.gesture();assert g3[0]==2 and g3[7]==1 and g3[8]==120
        finally:
            if player:player.close()
            core.close()
    print('Gesture sync PASS:',rows,'retained metadata PASS')

if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');p.add_argument('--media');a=p.parse_args();main(a.library,a.media)
