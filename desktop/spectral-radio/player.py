"""Single-owner desktop spectral radio evaluator. SDL2 is a separately installed runtime."""
import argparse
import ctypes as C
import ctypes.util
import os
from pathlib import Path
import sys
import time

ROOT = Path(__file__).resolve().parent
P, U, I, S = C.c_void_p, C.c_uint32, C.c_int, C.c_char_p

class AudioSpec(C.Structure):
    _fields_ = [('freq', I), ('format', C.c_uint16), ('channels', C.c_uint8),
                ('silence', C.c_uint8), ('samples', C.c_uint16), ('padding', C.c_uint16),
                ('size', U), ('callback', P), ('userdata', P)]

def bind(lib, name, ret, *args):
    f = getattr(lib, name); f.restype = ret; f.argtypes = args
    return f

class Core:
    def __init__(self):
        lib = C.CDLL(str(ROOT / ('spectral.dll' if os.name == 'nt' else 'libspectral.so')))
        self.destroy = bind(lib,'app_delete',None,P)
        self.mode = bind(lib,'app_mode',None,P,U)
        self.contact = bind(lib,'app_contact',None,P,U,U,U)
        self.cancel = bind(lib,'app_cancel',None,P)
        self.block = bind(lib,'app_block',None,P,C.POINTER(C.c_int16))
        self.frame = bind(lib,'app_frame',None,P,C.POINTER(C.c_uint16))
        self.stats = bind(lib,'app_stats',None,P,C.POINTER(U))
        self.ptr = bind(lib,'app_new',P)()
        if not self.ptr: raise MemoryError('core')
        self.pcm = (C.c_int16*128)(); self.rgb = (C.c_uint16*76800)(); self.info = (U*8)()
    def close(self): self.destroy(self.ptr)

class Player:
    def __init__(self, core):
        self.core = core
        path = os.environ.get('SDL2_LIBRARY') or (str(ROOT/'SDL2.dll') if os.name=='nt' else C.util.find_library('SDL2-2.0'))
        if not path: raise RuntimeError('SDL2 runtime missing; set SDL2_LIBRARY')
        s = C.CDLL(path)
        def f(name, ret, *args): return bind(s,'SDL_'+name,ret,*args)
        self.error = f('GetError', S)
        self.quit = f('Quit',None); self.destroy_window = f('DestroyWindow',None,P)
        self.destroy_renderer = f('DestroyRenderer',None,P); self.destroy_texture=f('DestroyTexture',None,P)
        self.close_audio=f('CloseAudioDevice',None,U); self.clear=f('ClearQueuedAudio',None,U)
        self.poll=f('PollEvent',I,P); self.keys=f('GetKeyboardState',C.POINTER(C.c_uint8),P)
        self.mouse=f('GetMouseState',U,C.POINTER(I),C.POINTER(I)); self.flags=f('GetWindowFlags',U,P)
        self.title=f('SetWindowTitle',None,P,S); self.queue=f('QueueAudio',I,U,P,U)
        self.queued=f('GetQueuedAudioSize',U,U); self.update=f('UpdateTexture',I,P,P,P,I)
        self.copy=f('RenderCopy',I,P,P,P,P); self.present=f('RenderPresent',None,P)
        self.win=self.renderer=self.texture=None; self.device=0; self.mode=0; self.lock=True
        self.held=False; self.frame_count=0; self.blocks=0; self.empty_observations=0; self.highwater=0
        if f('Init',I,U)(0x30)!=0: raise RuntimeError(self.err())
        try:
            self.win=f('CreateWindow',P,S,I,I,I,I,U)(b'Spectral radio evaluator',0x2fff0000,0x2fff0000,640,480,0)
            self.require(self.win)
            self.renderer=f('CreateRenderer',P,P,I,U)(self.win,-1,0); self.require(self.renderer)
            self.texture=f('CreateTexture',P,P,U,I,I,I)(self.renderer,0x15151002,1,320,240); self.require(self.texture)
            want=AudioSpec(24000,0x8010 if sys.byteorder=='little' else 0x9010,1,0,256,0,0,None,None)
            got=AudioSpec(); self.device=f('OpenAudioDevice',U,S,I,C.POINTER(AudioSpec),C.POINTER(AudioSpec),I)(None,0,C.byref(want),C.byref(got),0)
            self.require(self.device)
            if (got.freq,got.format,got.channels)!=(want.freq,want.format,want.channels): raise RuntimeError('audio format changed')
            self.pause=f('PauseAudioDevice',None,U,I)
            self.fill(); self.pause(self.device,0)
        except BaseException:
            self.close(); raise
    def err(self): return (self.error() or b'unknown SDL error').decode(errors='replace')
    def require(self, value):
        if not value: raise RuntimeError(self.err())
    def close(self):
        if self.device:
            self.clear(self.device); self.close_audio(self.device); self.device=0
        if self.texture: self.destroy_texture(self.texture); self.texture=None
        if self.renderer: self.destroy_renderer(self.renderer); self.renderer=None
        if self.win: self.destroy_window(self.win); self.win=None
        self.quit()
    def set_mode(self, mode):
        self.mode=mode; self.core.mode(self.core.ptr,mode)
    def mute(self):
        self.core.cancel(self.core.ptr); self.clear(self.device); self.lock=True; self.held=False
    def contact(self, down, x, y):
        c=self.core
        if not down:
            if self.held or self.lock: c.contact(c.ptr,0,0,0)
            if self.held: self.clear(self.device)
            self.held=False; self.lock=False; return
        if self.lock: return
        if not (0<=x<640 and 0<=y<480): self.mute(); return
        if y>=416: self.mute(); return
        self.held=True; c.contact(c.ptr,1,x//2,y//2)
    def fill(self):
        c=self.core; n=self.queued(self.device)
        if self.blocks and not n: self.empty_observations+=1
        # At most four blocks per pump; never exceed four 128-sample blocks.
        for _ in range(4):
            if n>=768: break
            c.block(c.ptr,c.pcm)
            if self.queue(self.device,c.pcm,256)!=0: raise RuntimeError(self.err())
            self.blocks+=1; n=self.queued(self.device); self.highwater=max(self.highwater,n)
    def render(self):
        c=self.core; c.frame(c.ptr,c.rgb)
        if self.update(self.texture,None,c.rgb,640) or self.copy(self.renderer,self.texture,None,None): raise RuntimeError(self.err())
        self.present(self.renderer); self.frame_count+=1
        c.stats(c.ptr,c.info); a=c.info
        mode=('LOCAL','MODELED AUX','MODELED BLACKOUT')[self.mode]
        self.title(self.win,f'Spectral | {mode} | lease {a[2]} | local {a[0]} remote {a[1]} | R: aux/local B: blackout M: mute Esc: quit'.encode())
    def run(self, smoke=False):
        # SDL event union is at most 56 bytes on mainstream SDL2 ABIs; allocate aligned 64 bytes.
        ev=(C.c_uint64*8)(); prev=set(); start=time.monotonic(); next_frame=start; prev_stage=-1
        while True:
            for _ in range(64):
                if not self.poll(ev): break
                if (ev[0]&0xffffffff)==0x100: return
            now=time.monotonic(); t=now-start
            if smoke:
                stage=0 if t<0.35 else 1 if t<1.3 else 2 if t<2.8 else 3 if t<3.8 else 4 if t<4.0 else 5 if t<4.6 else 6
                if stage!=prev_stage:
                    if stage==1 or stage==3: self.set_mode(1)
                    elif stage==2: self.set_mode(2)
                    elif stage==4 or stage==6: self.mute()
                    elif stage==5: self.contact(False,0,0)
                    prev_stage=stage
                if stage==0 and t<0.1: self.contact(False,0,0)
                elif stage<4 or stage==5: self.contact(True,40+(int(t*10)%9)*40,60+(int(t*10)%5)*50)
                if stage==5 and t>=4.2:
                    self.core.stats(self.core.ptr,self.core.info); assert self.core.info[5]==1 and any(self.core.pcm)
                if t>=4.9: break
            else:
                k=self.keys(None); active={i for i in (5,16,21,41) if k[i]}
                if 41 in active: return
                if 21 in active-prev: self.set_mode(0 if self.mode!=0 else 1)
                if 5 in active-prev: self.set_mode(1 if self.mode==2 else 2)
                if 16 in active-prev: self.mute()
                prev=active
                x=I(); y=I(); down=bool(self.mouse(C.byref(x),C.byref(y))&1)
                if not self.flags(self.win)&0x200:
                    if self.held: self.mute()
                    self.lock=True
                elif 16 not in active: self.contact(down,x.value,y.value)
            self.fill()
            if now>=next_frame: self.render(); next_frame=now+1/30
            time.sleep(.001)
        self.core.stats(self.core.ptr,self.core.info); a=list(self.core.info)
        print(f'SDL dummy smoke: {self.blocks} blocks, {self.frame_count} presented frames, local={a[0]} remote={a[1]} drops={a[3]} queue_refusals={a[4]} active={a[5]} max_queued_bytes={self.highwater} empty_observations={self.empty_observations}')
        assert a[0]>0 and a[1]>0 and a[3]>0 and a[4]==0 and a[5]==0
        assert self.highwater<=1024 and self.frame_count>50 and all(v==0 for v in self.core.pcm)

def main():
    parser=argparse.ArgumentParser(); parser.add_argument('--smoke',action='store_true'); args=parser.parse_args()
    if args.smoke: os.environ['SDL_VIDEODRIVER']='dummy'; os.environ['SDL_AUDIODRIVER']='dummy'
    c=Core(); p=None
    try:
        p=Player(c); p.run(args.smoke)
    finally:
        if p: p.close()
        c.close()
if __name__=='__main__': main()
