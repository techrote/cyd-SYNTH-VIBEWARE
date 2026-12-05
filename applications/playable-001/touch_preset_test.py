"""Touchscreen preset-slot/save/load regression through actual Player dispatch."""
import importlib.util
import json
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


def main(library):
    with tempfile.TemporaryDirectory(prefix='vibeware touch presets ') as td:
        root=Path(td); core=Core(library); player=None
        try:
            player=Player(core,root/'preset.json',root/'capture.wav')
            player.key(61); assert player.slot==3 and (core.ui_poll()&3)==3  # F4 mirrors native highlight
            core.select(5);core.contact(0,0,0)
            assert core.set_poly([3,2,70,3,180]) and core.set_mix([80,2,55,40])
            # Open MIX from native top tab, then choose slot 3.
            touch(player,260,10); assert core.mix()[4]
            touch(player,95,230); assert player.slot==2
            # Held slot contact cannot drift into a mixer slider.
            before=core.mix()[:4]
            player.contact(True,95*2,230*2);player.contact(True,300*2,155*2);player.contact(False,0,0)
            assert core.mix()[:4]==before and player.slot==2
            # Native SAVE command -> Player file persistence.
            touch(player,190,230)
            path=root/'preset-3.json'; assert path.exists()
            saved=json.loads(path.read_text(encoding='utf-8'))
            assert saved['version']==4 and saved['poly']==[3,2,70,3,180] and saved['mix']==[80,2,55,40]
            # Mutate both native layers, then load by touch.
            assert core.set_poly([0,0,20,0,120]) and core.set_mix([100,0,35,35])
            touch(player,280,230)
            assert core.poly()[:3]+core.poly()[7:9]==[3,2,70,3,180]
            assert core.mix()[:4]==[80,2,55,40]
            assert core.status()[0]==5 and not core.mix()[4]  # load returns to instrument surface, silent lifecycle
            core.block(core.pcm); assert not any(core.pcm)
            assert player.slot==2 and 'loaded' in player.notice.lower()
            print('MIX touchscreen slot3/save/load PASS; held slot drag isolated; v4 poly+mix restored; load silent')
        finally:
            if player: player.close()
            core.close()


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');a=p.parse_args();main(a.library)
