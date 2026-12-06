"""Finite scene ordering/ownership and relative factory-preset correction."""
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

def touch(player,x,y,release=True):
    player.contact(True,x*2,y*2)
    if release: player.contact(False,0,0)

def app_y(body_y):
    return 26 + (body_y*214 + 239)//240

def open_scene(player):
    for _ in range(4): touch(player,260,10)

def queued_tone(core,x):
    core.contact(1,x,app_y(80));core.contact(0,0,0)

def main(library):
    with tempfile.TemporaryDirectory(prefix='vibeware scene order ') as td:
        root=Path(td);core=Core(library);player=None
        try:
            player=Player(core,root/'preset.json',root/'capture.wav')
            core.select(5);core.contact(0,0,0)
            # CAP must include an earlier accepted but not-yet-rendered TONE touch.
            assert core.set_poly([2,1,55,0,120]) and core.set_mix([90,2,20,10])
            queued_tone(core,300); samples=core.status()[6]
            open_scene(player); touch(player,65,65)
            assert core.scene()[4] > 80 and core.status()[6]==samples,core.scene()
            # CAP B and select A/B.
            assert core.set_poly([2,1,90,0,120]) and core.set_mix([70,3,80,50]);touch(player,132,65)
            touch(player,65,108);touch(player,132,151)
            # Earlier queued TONE must not overwrite A/B/MORPH scene application on the next block.
            def same_batch(action,expected):
                touch(player,260,10)  # SCN -> instrument
                core.contact(1,300,app_y(80));core.contact(0,0,0)
                open_scene(player);touch(player,*action)
                immediate=core.poly()[2];core.block(core.pcm);after=core.poly()[2]
                assert immediate==after==expected,(action,immediate,after,expected)
            touch(player,14,200)  # morph 0 -> A
            same_batch((65,108),core.scene()[4])
            touch(player,306,200) # morph 100 -> B
            same_batch((132,151),core.scene()[5])
            touch(player,14,200)  # back A, then same-batch morph midpoint
            same_batch((160,200),round((core.scene()[4]+core.scene()[5])/2))
            # Build retained gesture; valid A/B stops it, invalid morph does not.
            touch(player,260,10); [touch(player,260,10) for _ in range(3)]
            touch(player,110,38)
            for block in range(24):
                if block%8==0: touch(player,60+block*5,80+block)
                core.block(core.pcm)
            touch(player,110,38);g=core.gesture();assert g[0]==2 and g[1]>2;glen=g[1]
            touch(player,260,10);assert core.ui_page()==4
            # Invalidate B by using a fresh core scene bank is not available; instead select invalid A slot 4: loop must remain playing.
            before=core.scene();touch(player,266,108);assert core.scene()[1]==before[1] and core.gesture()[0]==2
            touch(player,65,108);assert core.gesture()[0]==0 and core.gesture()[1]==glen
            # Relative P: a pending touch preset selection must commit before cycling.
            touch(player,260,10)  # SCN -> instrument
            def preset_touch(instrument,preset):
                x=(preset*320)//6 + 20
                body_y={0:220,1:10,2:10,3:10,5:16}[instrument]
                if instrument==0: x=preset*32+16
                core.contact(1,x,app_y(body_y));core.contact(0,0,0)
            for instrument in (0,1,2,3,5):
                core.select(instrument);core.contact(0,0,0)
                for preset in range(6):
                    preset_touch(instrument,preset)
                    samples=core.status()[6];player.key(19)
                    assert core.status()[1]==(preset+1)%6 and core.status()[6]==samples,(instrument,preset,core.status())
            print('Scene ordering PASS: CAP/MORPH/A/B queued controls, gesture ownership, relative P zero-sample cycle')
        finally:
            if player:player.close()
            core.close()

if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');a=p.parse_args();main(a.library)
