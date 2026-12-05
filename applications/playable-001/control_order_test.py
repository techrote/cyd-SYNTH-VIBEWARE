"""Focused PLAYABLE-004 touch ownership and same-pump preset ordering regression."""
import importlib.util
import json
import os
from pathlib import Path
import tempfile

os.environ.setdefault('SDL_VIDEODRIVER','dummy')
os.environ.setdefault('SDL_AUDIODRIVER','dummy')

HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('vibeware_player',HERE/'player.py')
player_module=importlib.util.module_from_spec(spec);spec.loader.exec_module(player_module)
Core,Player=player_module.Core,player_module.Player


def app_y(body_y):
    return 26 + (body_y * 214 + 239) // 240


def desktop(x, body_y):
    return x * 2, app_y(body_y) * 2


def tap(player, x, body_y):
    px,py=desktop(x,body_y)
    player.contact(True,px,py);player.contact(False,0,0)


def native_hold(core, x0, y0, x1, y1):
    core.contact(1,x0,app_y(y0));core.contact(1,x1,app_y(y1));core.contact(0,0,0);core.commit_controls()


def main(library):
    with tempfile.TemporaryDirectory(prefix='vibeware controls ') as td:
        preset=Path(td)/'preset.json';capture=Path(td)/'capture.wav'
        core=Core(library);player=None
        try:
            player=Player(core,preset,capture)
            core.select(5);core.contact(0,0,0)
            tap(player,300,16)
            tap(player,300,80)
            tap(player,20,225)
            tap(player,319,225)
            before=core.status()[6]
            player.key(22)
            after=core.status()[6]
            doc=json.loads(preset.read_text(encoding='utf-8'))
            assert before==after,(before,after)
            assert doc['version']==4 and doc['poly'][0]==5 and doc['poly'][2]>80 and doc['poly'][3]==1 and doc['poly'][4]==240,doc

            assert core.set_poly([0,0,55,0,120])
            native_hold(core,20,225,300,80)
            p=core.poly();assert p[2]==55 and p[7]==1,(p[2],p[7],p[8])

            assert core.set_poly([0,0,55,1,120])
            core.contact(1,220,app_y(225));core.commit_controls();bpm0=core.poly()[8]
            core.contact(1,300,app_y(80));core.commit_controls();p=core.poly();assert p[2]==55 and p[8]==bpm0,(p[2],p[8],bpm0)
            core.contact(1,300,app_y(225));core.commit_controls();p=core.poly();assert p[2]==55 and p[8]>bpm0,(p[2],p[8],bpm0)
            core.contact(0,0,0);core.commit_controls()

            native_hold(core,300,80,300,80);assert core.poly()[2]>80
            print(f'ordered save v4 patch={doc["poly"][0]} tone={doc["poly"][2]} arp={doc["poly"][3]} bpm={doc["poly"][4]}; samples unchanged={before}; cross-region ownership PASS')
        finally:
            if player: player.close()
            core.close()


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');a=p.parse_args();main(a.library)
