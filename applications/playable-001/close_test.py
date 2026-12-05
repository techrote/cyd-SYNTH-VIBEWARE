"""Focused SDL close-only lifecycle regression; uses actual Player event dispatch."""
import ctypes as C
import ctypes.util
import importlib.util
import os
import tempfile
from pathlib import Path

HERE=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('vibeware_player',HERE/'player.py')
player_module=importlib.util.module_from_spec(spec);spec.loader.exec_module(player_module)
Core,Player=player_module.Core,player_module.Player


def main(library):
    os.environ['SDL_VIDEODRIVER']='dummy'
    os.environ['SDL_AUDIODRIVER']='dummy'
    os.environ['SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE']='0'
    with tempfile.TemporaryDirectory(prefix='vibeware close ') as td:
        core=Core(library); player=None
        try:
            player=Player(core,Path(td)/'preset.json',Path(td)/'capture.wav')
            core.select(0); core.contact(0,0,0); core.contact(1,120,100)
            for _ in range(8): player.fill()
            before=core.status()[3]
            event=(C.c_uint64*8)()
            raw=(C.c_uint8*64).from_buffer(event)
            C.c_uint32.from_buffer(raw,0).value=0x200
            C.c_uint32.from_buffer(raw,4).value=0
            C.c_uint32.from_buffer(raw,8).value=1
            raw[12]=14
            lib=C.CDLL(os.environ.get('SDL2_LIBRARY') or (str(Path(__file__).resolve().parent/'SDL2.dll') if os.name=='nt' else ctypes.util.find_library('SDL2-2.0')))
            push=lib.SDL_PushEvent; push.restype=C.c_int; push.argtypes=[C.c_void_p]
            assert push(C.byref(event))==1
            player.run(False)
            after=core.status()[3]
            assert after>before,(before,after)
            core.block(core.pcm); assert not any(core.pcm)
            assert player.resets>=1
            print(f'close-only event: generation {before}->{after}, audio cleared, run returned; resets={player.resets}')
        finally:
            if player: player.close()
            core.close()


if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser();p.add_argument('library');a=p.parse_args();main(a.library)
