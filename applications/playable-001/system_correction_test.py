"""PLAYABLE-006 exact counter raster and mixed touch/keyboard ordering regression."""
import hashlib
import importlib.util
import os
from pathlib import Path
import tempfile

os.environ.setdefault('SDL_VIDEODRIVER','dummy')
os.environ.setdefault('SDL_AUDIODRIVER','dummy')
HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('vibeware_player',HERE/'player.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
Core,Player,U=m.Core,m.Player,m.U


def app_y(body_y):
    return 26 + (body_y * 214 + 239) // 240


def queued_rate(core,x):
    core.contact(1,x,app_y(225))


def release(core):
    core.contact(0,0,0);core.commit_controls()


def main(library):
    with tempfile.TemporaryDirectory(prefix='vibeware system correction ') as td:
        root=Path(td);core=Core(library);player=None
        try:
            player=Player(core,root/'preset.json',root/'capture.wav')
            core.select(5);core.contact(0,0,0)
            samples0=core.status()[6]

            queued_rate(core,319);player.key(54);assert core.poly()[8]==235;release(core)
            assert core.status()[6]==samples0

            queued_rate(core,150);player.key(55);assert core.poly()[8]==65;release(core)
            assert core.status()[6]==samples0

            queued_rate(core,234);player.key(55);player.key(55);assert core.poly()[8]==159;release(core)
            assert core.status()[6]==samples0

            # Earlier touch ARP toggle is also committed before the relative keyboard cycle.
            core.contact(1,20,app_y(225));player.key(4);assert core.poly()[7]==2;release(core)
            assert core.status()[6]==samples0

            # Open MIX then SYSTEM and prove large runtime counters raster distinctly.
            player.contact(True,260*2,10*2);player.contact(False,0,0)
            player.contact(True,260*2,10*2);player.contact(False,0,0)
            assert core.ui_page()==2
            values=(999,1000,1001,999999,4294967295)
            hashes=[]
            for value in values:
                data=(U*8)(0,6,value,value,1,0,0,value)
                assert core.runtime_set(data)
                core.frame(core.rgb)
                hashes.append(hashlib.sha256(bytes(core.rgb)).hexdigest())
            assert len(set(hashes))==len(values),hashes
            print('SYSTEM exact uint32 raster 5/5 distinct; mixed touch->relative ARP/RATE 4/4 PASS; shortcut sample clock unchanged')
        finally:
            if player: player.close()
            core.close()


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');a=p.parse_args();main(a.library)
