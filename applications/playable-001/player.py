"""Desktop owner evaluator; the five engines and RGB565 screens are native C++.
One owner thread produces audio blocks, updates controls and presents frames.
SDL queued audio is asynchronous; no Python or DSP callback is registered.
"""
import argparse
import ctypes as C
import ctypes.util
import json
import os
from pathlib import Path
import struct
import sys
import time
import wave

P, U, I, S = C.c_void_p, C.c_uint32, C.c_int, C.c_char_p
NAMES = ('PHASESPACE', 'CHRONOGRID', 'MEMBRANE', 'XENOBIO', 'SPECTRAL')
GUIDES = ('Hold XY; bottom patch, quantize, morph, loop', 'Paint steps; bottom play, restart, tempo',
          'Strike/rub; top material; edges stretch/pin', 'Feed/attract/disturb; top scene', 'XY pad; right pitch/level; R auxiliary B blackout')


def bind(lib, name, restype, *args):
    f = getattr(lib, name)
    f.restype, f.argtypes = restype, args
    return f


class Core:
    def __init__(self, path):
        lib = C.CDLL(str(Path(path).resolve()))
        self.ptr = bind(lib, 'vi_new', P)()
        if not self.ptr:
            raise MemoryError('native app')
        self._destroy = bind(lib, 'vi_delete', None, P)
        self.pcm, self.rgb, self.info, self.state = (C.c_int16*256)(), (C.c_uint16*76800)(), (U*15)(), (U*32)()
        for name, ret, args in [('contact', None, (U,I,I)), ('cancel',None,()), ('select',None,(U,)),
                                ('mode',None,(U,)), ('preset',U,(U,)), ('block',None,(C.POINTER(C.c_int16),)),
                                ('frame',None,(C.POINTER(C.c_uint16),)), ('stats',None,(C.POINTER(U),)),
                                ('save',None,(C.POINTER(U),)), ('load',U,(C.POINTER(U),))]:
            f = bind(lib, 'vi_'+name, ret, P, *args)
            setattr(self, name, lambda *a, fn=f: fn(self.ptr,*a))

    def close(self):
        if self.ptr:
            self._destroy(self.ptr)
            self.ptr = None

    def status(self):
        self.stats(self.info)
        return list(self.info)

    def snapshot(self):
        self.save(self.state)
        return list(self.state)

    def restore(self, values):
        if not isinstance(values,list) or len(values)!=32 or any(type(x) is not int or not 0<=x<2**32 for x in values):
            return False
        return bool(self.load((U*32)(*values)))


class AudioSpec(C.Structure):
    _fields_ = [('freq',I),('format',C.c_uint16),('channels',C.c_uint8),('silence',C.c_uint8),
                ('samples',C.c_uint16),('padding',C.c_uint16),('size',U),('callback',P),('userdata',P)]


class Player:
    def __init__(self, core, preset_file, capture_file):
        self.c = core
        self.preset_file, self.capture_file = Path(preset_file), Path(capture_file)
        lib = C.CDLL(os.environ.get('SDL2_LIBRARY') or (str(Path(__file__).resolve().parent/'SDL2.dll') if os.name=='nt' else C.util.find_library('SDL2-2.0')))
        def f(name, ret, *args): return bind(lib,'SDL_'+name,ret,*args)
        self.error=f('GetError',S); self.quit=f('Quit',None)
        self.win=self.renderer=self.texture=None; self.device=0
        self.destroy_window=f('DestroyWindow',None,P); self.destroy_renderer=f('DestroyRenderer',None,P); self.destroy_texture=f('DestroyTexture',None,P)
        self.close_audio=f('CloseAudioDevice',None,U); self.clear=f('ClearQueuedAudio',None,U)
        self.poll=f('PollEvent',I,P); self.mouse=f('GetMouseState',U,C.POINTER(I),C.POINTER(I))
        self.flags=f('GetWindowFlags',U,P); self.title=f('SetWindowTitle',None,P,S)
        self.queue=f('QueueAudio',I,U,P,U); self.queued=f('GetQueuedAudioSize',U,U)
        self.update=f('UpdateTexture',I,P,P,P,I); self.copy=f('RenderCopy',I,P,P,P,P); self.present=f('RenderPresent',None,P)
        self.generation=core.status()[3]; self.frames=self.blocks=self.empty=self.highwater=0
        self.held=False; self.recording=None; self.notice=''; self.focus=True
        self.require(f('Init',I,U)(0x30)==0)
        try:
            self.win=f('CreateWindow',P,S,I,I,I,I,U)(b'CYD VIBEWARE',0x2fff0000,0x2fff0000,640,480,0); self.require(self.win)
            self.renderer=f('CreateRenderer',P,P,I,U)(self.win,-1,0); self.require(self.renderer)
            self.texture=f('CreateTexture',P,P,U,I,I,I)(self.renderer,0x15151002,1,320,240); self.require(self.texture)
            want=AudioSpec(24000,0x8010 if sys.byteorder=='little' else 0x9010,2,0,256,0,0,None,None); got=AudioSpec()
            self.device=f('OpenAudioDevice',U,S,I,C.POINTER(AudioSpec),C.POINTER(AudioSpec),I)(None,0,C.byref(want),C.byref(got),0); self.require(self.device)
            if (got.freq,got.format,got.channels)!=(want.freq,want.format,want.channels): raise RuntimeError('audio format mismatch')
            self.fill(); f('PauseAudioDevice',None,U,I)(self.device,0)
        except BaseException:
            self.close(); raise

    def require(self, ok):
        if not ok: raise RuntimeError((self.error() or b'SDL error').decode(errors='replace'))

    def close(self):
        try:
            self.finish_capture()
        finally:
            if self.device: self.clear(self.device); self.close_audio(self.device); self.device=0
            if self.texture: self.destroy_texture(self.texture); self.texture=None
            if self.renderer: self.destroy_renderer(self.renderer); self.renderer=None
            if self.win: self.destroy_window(self.win); self.win=None
            self.quit()

    def finish_capture(self):
        if self.recording is not None:
            with wave.open(str(self.capture_file),'wb') as w:
                w.setparams((2,2,24000,0,'NONE','not compressed')); w.writeframes(self.recording)
            self.recording=None; self.notice='WAV saved'

    def panic(self):
        self.c.cancel(); self.held=False; self.clear(self.device)

    def contact(self, down, x, y):
        self.c.contact(int(down),x//2,y//2)
        self.held=down

    def key(self, code):
        c=self.c; info=c.status()
        if 30<=code<=34: c.select(code-30)
        elif code==41 or code==16: self.panic()
        elif code==19: c.preset((info[1]+1)%6)
        elif code==21: c.mode(0 if info[4] else 1)
        elif code==5: c.mode(1 if info[4]==2 else 2)
        elif code==22:
            tmp=self.preset_file.with_suffix('.tmp')
            try:
                tmp.write_text(json.dumps(c.snapshot()),encoding='utf-8'); os.replace(tmp,self.preset_file); self.notice='Preset saved'
            except OSError as e: self.notice=str(e)
        elif code==15:
            try:
                if self.preset_file.stat().st_size>4096: raise ValueError('oversized preset')
                self.notice='Preset loaded' if c.restore(json.loads(self.preset_file.read_text(encoding='utf-8'))) else 'Invalid preset refused'
            except (OSError,ValueError) as e: self.notice=str(e)
        elif code==14:
            if self.recording is None: self.recording=bytearray(); self.notice='Recording digital mix'
            else: self.finish_capture()

    def fill(self):
        c=self.c; g=c.status()[3]
        if g!=self.generation:
            self.clear(self.device); self.generation=g
        n=self.queued(self.device)
        if self.blocks and not n: self.empty+=1
        for _ in range(4):
            if n>=1536: break
            c.block(c.pcm)
            self.require(self.queue(self.device,c.pcm,512)==0)
            if self.recording is not None:
                # At most two minutes of the digital mix; disk I/O only on stop.
                self.recording.extend(bytes(c.pcm))
                if len(self.recording)>=24000*4*120: self.finish_capture()
            n=self.queued(self.device); self.blocks+=1; self.highwater=max(self.highwater,n)

    def render(self):
        c=self.c; c.frame(c.rgb)
        self.require(self.update(self.texture,None,c.rgb,640)==0)
        self.require(self.copy(self.renderer,self.texture,None,None)==0); self.present(self.renderer)
        self.frames+=1; info=c.status(); mode=('LOCAL','MODELED AUX','MODELED BLACKOUT')[info[4]]
        self.title(self.win, f'{NAMES[info[0]]} | {GUIDES[info[0]]} | preset {info[1]+1} peak {info[2]} | {mode} | S/L save/load K record P patch M panic Q quit | {self.notice}'.encode())

    def run(self, smoke=False):
        event=(C.c_uint64*8)(); start=time.monotonic(); next_frame=start; stage=-1
        while True:
            for _ in range(64):
                if not self.poll(event): break
                raw=bytes(event); kind=struct.unpack_from('=I',raw)[0]
                if kind==0x100: return
                if smoke: continue
                if kind==0x200 and raw[12]==13: self.focus=False; self.panic()
                elif kind==0x200 and raw[12]==12: self.focus=True
                elif kind==0x300 and raw[13]==0:
                    code=struct.unpack_from('=i',raw,16)[0]
                    if code==20: return
                    self.key(code)
                elif kind in (0x401,0x402) and raw[16]==1:
                    x,y=struct.unpack_from('=ii',raw,20)
                    if kind==0x402 or self.focus: self.contact(kind==0x401,x,y)
                elif kind==0x400 and self.held and self.focus:
                    x,y=struct.unpack_from('=ii',raw,20); self.contact(True,x,y)
            now=time.monotonic()
            if smoke:
                n=min(5,int((now-start)/0.75))
                if n!=stage:
                    self.contact(False,0,0); self.c.cancel(); self.contact(False,0,0)
                    if n==5: break
                    self.c.select(n); self.contact(False,0,0)
                    if n==1: self.contact(True,40,450); self.fill(); self.contact(False,0,0)
                    stage=n
                if n!=1: self.contact(True,100+int((now-start)*80)%300,180)
            elif self.focus:
                x,y=I(),I(); down=bool(self.mouse(C.byref(x),C.byref(y))&1)
                if not down: self.contact(False,0,0)
                elif self.held: self.contact(True,x.value,y.value)
            self.fill()
            if now>=next_frame: self.render(); next_frame=now+1/30
            time.sleep(.001)
        self.fill()
        print(f'SDL dummy: {self.blocks} stereo blocks, {self.frames} frames, queue highwater {self.highwater} bytes, empty observations {self.empty}')
        assert self.frames>45 and self.blocks>400 and self.highwater<=2048


def main():
    p=argparse.ArgumentParser(); p.add_argument('--library',default=str(Path(__file__).resolve().parent/('playable.dll' if os.name=='nt' else 'libplayable.so')))
    p.add_argument('--preset',default='vibeware-preset.json'); p.add_argument('--capture',default='vibeware-capture.wav'); p.add_argument('--smoke',action='store_true'); a=p.parse_args()
    if a.smoke: os.environ['SDL_VIDEODRIVER']='dummy'; os.environ['SDL_AUDIODRIVER']='dummy'
    c=Core(a.library); player=None
    try:
        player=Player(c,a.preset,a.capture); player.run(a.smoke)
    finally:
        try:
            if player: player.close()
        finally: c.close()


if __name__=='__main__': main()
