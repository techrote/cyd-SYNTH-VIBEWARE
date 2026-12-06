"""Actual Player/system-page runtime, latency and recording regression."""
import importlib.util
import os
from pathlib import Path
import tempfile
import time
import wave

os.environ.setdefault('SDL_VIDEODRIVER','dummy')
os.environ.setdefault('SDL_AUDIODRIVER','dummy')
HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('vibeware_player',HERE/'player.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
Core,Player=m.Core,m.Player


def touch(player,x,y):
    player.contact(True,x*2,y*2);player.contact(False,0,0)


def main(library, media=None):
    with tempfile.TemporaryDirectory(prefix='vibeware system ') as td:
        root=Path(td);core=Core(library);player=None
        try:
            player=Player(core,root/'preset.json',root/'system-capture.wav')
            core.select(4);core.contact(0,0,0);core.mode(1)
            # Header MIX -> SYSTEM via two taps.
            touch(player,260,10);assert core.ui_page()==1
            touch(player,260,10);assert core.ui_page()==2
            player.render();data=(m.U*8)();core.runtime_get(data);before=list(data)
            assert before[1]==6 and before[4]==1 and before[5]==0
            # Touch LATENCY cycles balanced -> safe and is reflected into native status on render.
            touch(player,70,230);assert player.latency=='safe' and player.target==10*512
            player.render();core.runtime_get(data);after=list(data);assert after[1]==10 and after[4]==2
            # Touch RECORD, produce actual generated digital mix, then touch STOP REC.
            touch(player,240,230);assert player.recording is not None
            player.clear_audio()
            for _ in range(4): player.fill(); time.sleep(.003)
            assert player.recording and len(player.recording)>0
            touch(player,240,230);assert player.recording is None and player.writer is not None
            player.writer.join();player.poll_capture();capture=root/'system-capture.wav';assert capture.exists()
            with wave.open(str(capture),'rb') as w: assert w.getnchannels()==2 and w.getframerate()==24000 and w.getnframes()>0
            player.render();core.runtime_get(data);final=list(data);assert final[5]==0 and final[6]==0
            if media:
                out=Path(media);out.mkdir(parents=True,exist_ok=True)
                core.frame(core.rgb)
                rgb=bytearray()
                for v in core.rgb: rgb.extend(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
                (out/'system-status.ppm').write_bytes(b'P6\n320 240\n255\n'+rgb)
            # MIX header advances SYS -> XY -> SCN -> instrument without changing instrument.
            touch(player,260,10);assert core.ui_page()==3 and core.status()[0]==4
            touch(player,260,10);assert core.ui_page()==4 and core.status()[0]==4
            touch(player,260,10);assert core.ui_page()==0 and core.status()[0]==4
            print(f'SYSTEM page PASS: queue {after[0]}/{after[1]}, profile safe, empties {after[2]}, resets {after[3]}, recording WAV frames >0, worker mode AUX')
        finally:
            if player: player.close()
            core.close()


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');p.add_argument('--media');a=p.parse_args();main(a.library,a.media)
