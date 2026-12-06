"""Finite PLAYABLE-009 correction: visibility, metadata, and REC ordering."""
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

YELLOW=0xffe0
PATH=0x7bef

def touch(player,x,y):
    player.contact(True,x*2,y*2);player.contact(False,0,0)

def app_y(body_y):
    return 26 + (body_y*214 + 239)//240

def open_xy(player):
    for _ in range(3): touch(player,260,10)

def marker_counts(core):
    core.frame(core.rgb)
    yellow=path=right_path=0
    for y in range(52,176):
        row=y*320
        for x in range(14,306):
            v=core.rgb[row+x]
            yellow += v==YELLOW
            path += v==PATH
        right_path += core.rgb[row+305]==PATH
    return yellow,path,right_path

def ordering_case(library,x,cycles):
    with tempfile.TemporaryDirectory(prefix='vibeware rec order ') as td:
        core=Core(library);player=None
        try:
            player=Player(core,Path(td)/'preset.json',Path(td)/'capture.wav')
            core.select(5);core.contact(0,0,0);assert core.set_poly([2,1,65,0,120])
            samples=core.status()[6]
            # Accepted native RATE touch remains queued; no block/explicit commit.
            player.contact(True,x*2,app_y(225)*2);player.contact(False,0,0)
            open_xy(player)
            for _ in range(cycles):touch(player,50,38)
            touch(player,110,38)
            bpm=core.poly()[8];g=core.gesture()
            beats=(0,1,2,4)[cycles]
            expected=256 if not beats else min(256,math.ceil(24000*60*beats/(bpm*128*4)))
            assert g[0]==1 and g[5]==beats and g[6]==expected and g[8]==bpm,(x,cycles,bpm,g,expected)
            assert core.status()[6]==samples
            core.cancel();core.block(core.pcm);assert not any(core.pcm)
            return bpm,expected
        finally:
            if player:player.close()
            core.close()

def main(library, media=None):
    # First captured point at wet=100 is visible even before a playable loop exists.
    with tempfile.TemporaryDirectory(prefix='vibeware marker ') as td:
        core=Core(library);player=None
        try:
            player=Player(core,Path(td)/'preset.json',Path(td)/'capture.wav')
            core.select(5);core.contact(0,0,0);assert core.set_mix([90,3,100,30]);open_xy(player)
            touch(player,110,38);g=core.gesture();assert g[0]==1 and g[1]==1
            yellow,path,right=marker_counts(core);assert yellow>0,(yellow,path,right)

            # Capture a second point at wet=100 with different feedback; stop to loop.
            for _ in range(4):core.block(core.pcm)
            touch(player,306,70)
            for _ in range(4):core.block(core.pcm)
            touch(player,110,38);assert core.gesture()[0]==2
            yellow,path,right=marker_counts(core)
            assert yellow>0 and path>0 and right>0,(yellow,path,right)
            if media:
                out=Path(media);out.mkdir(parents=True,exist_ok=True)
                rgb=bytearray()
                for v in core.rgb:rgb.extend(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
                (out/'gesture-correction.ppm').write_bytes(b'P6\n320 240\n255\n'+rgb)

            # Stop loop, select NEXT 2 beats: retained loop metadata remains FREE.
            touch(player,190,38);assert core.gesture()[0]==0
            touch(player,50,38);touch(player,50,38)
            g=core.gesture();assert g[5]==2 and g[7]==0 and g[8]==120,g
            touch(player,190,38);g=core.gesture();assert g[0]==2 and g[7]==0 and g[8]==120
        finally:
            if player:player.close()
            core.close()

    rows=[ordering_case(library,150,1),ordering_case(library,234,2),ordering_case(library,319,1)]
    assert rows[0][0]==60 and rows[2][0]==240,rows
    print('Gesture correction PASS: first marker, wet100 path/playhead, retained LOOP metadata, RATE->REC ordering',rows)

if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');p.add_argument('--media');a=p.parse_args();main(a.library,a.media)
