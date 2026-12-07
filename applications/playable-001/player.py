"""Desktop owner evaluator; the six engines and RGB565 screens are native C++.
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
import threading
import time
import wave

LATENCY = {'low': 3, 'balanced': 6, 'safe': 10}
P, U, I, S = C.c_void_p, C.c_uint32, C.c_int, C.c_char_p
NAMES = ('PHASESPACE', 'CHRONOGRID', 'MEMBRANE', 'XENOBIO', 'SPECTRAL', 'POLYPHASE')
GUIDES = ('Hold XY; bottom patch, quantize, morph, loop', 'Paint steps; bottom play, restart, tempo',
          'Strike/rub; top material; edges stretch/pin', 'Feed/attract/disturb; top scene', 'XY pad; right pitch/level; R auxiliary B blackout', 'A-L / Q-O notes; bottom ARP/RATE; CTRL shortcuts')
# SDL scancodes in the same order as the native donor scale.
NOTE_KEYS = {code: note for note, code in enumerate((4,22,7,9,10,11,13,14,15,20,26,8,21,23,28,24,12,18))}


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
                                ('commit_controls',None,()), ('save',None,(C.POINTER(U),)), ('load',U,(C.POINTER(U),)),
                                ('mix_toggle',None,()), ('mix_get',None,(C.POINTER(U),)),
                                ('mix_set',U,(C.POINTER(U),)), ('ui_poll',U,()), ('ui_slot',U,(U,)), ('ui_page',U,()),
                                ('runtime_set',U,(C.POINTER(U),)), ('runtime_get',None,(C.POINTER(U),)), ('gesture_get',None,(C.POINTER(U),)), ('scene_get',None,(C.POINTER(U),)),
                                ('poly_key',None,(U,U)), ('poly_get',None,(C.POINTER(U),)),
                                ('poly_set',U,(C.POINTER(U),))]:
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


    def mix(self):
        a = (U*5)(); self.mix_get(a); return list(a)

    def set_mix(self, values):
        if not valid_mix(values): return False
        return bool(self.mix_set((U*4)(*values)))

    def poly(self):
        a = (U*9)(); self.poly_get(a); return list(a)

    def set_poly(self, values):
        return valid_poly(values) and bool(self.poly_set((U*5)(*values)))

    def gesture(self):
        a=(U*9)(); self.gesture_get(a); return list(a)

    def scene(self):
        a=(U*8)(); self.scene_get(a); return list(a)

    def document(self):
        # Save is an ordering boundary: apply accepted queued touch controls
        # without advancing DSP/sample time before serializing state.
        self.commit_controls()
        poly=self.poly()
        return {'version': 4, 'core': self.snapshot(), 'mix': self.mix()[:4], 'poly': poly[:3]+poly[7:9]}

    def restore_document(self, doc):
        poly = [0,0,55,0,120]
        if isinstance(doc, list):
            values, settings = doc, [100,0,35,35]
        elif isinstance(doc, dict) and type(doc.get('version')) is int:
            if doc['version']==2 and set(doc)=={'version','core','mix'}:
                values, settings = doc['core'], doc['mix']
            elif doc['version']==3 and set(doc)=={'version','core','mix','poly'}:
                values, settings, old_poly = doc['core'], doc['mix'], doc['poly']; poly=old_poly+[0,120] if valid_poly_v3(old_poly) else old_poly
            elif doc['version']==4 and set(doc)=={'version','core','mix','poly'}:
                values, settings, poly = doc['core'], doc['mix'], doc['poly']
            else: return False
        else: return False
        if not valid_mix(settings) or not valid_poly(poly) or not self.restore(values): return False
        return self.set_mix(settings) and self.set_poly(poly)


def valid_poly_v3(values):
    return (isinstance(values,list) and len(values)==3 and
            all(type(v) is int and 0<=v<=limit for v,limit in zip(values,(5,3,100))))


def valid_poly(values):
    return (isinstance(values,list) and len(values)==5 and valid_poly_v3(values[:3]) and
            type(values[3]) is int and 0<=values[3]<=3 and type(values[4]) is int and 60<=values[4]<=240)


def valid_mix(values):
    return (isinstance(values,list) and len(values)==4 and
            all(type(v) is int and 0<=v<=limit for v,limit in zip(values,(100,3,100,60))))


class AudioSpec(C.Structure):
    _fields_ = [('freq',I),('format',C.c_uint16),('channels',C.c_uint8),('silence',C.c_uint8),
                ('samples',C.c_uint16),('padding',C.c_uint16),('size',U),('callback',P),('userdata',P)]


class Player:
    def __init__(self, core, preset_file, capture_file, latency="balanced"):
        self.c = core
        self.preset_file, self.capture_file = Path(preset_file), Path(capture_file)
        lib = C.CDLL(os.environ.get('SDL2_LIBRARY') or (str(Path(__file__).resolve().parent/'SDL2.dll') if os.name=='nt' else C.util.find_library('SDL2-2.0')))
        def f(name, ret, *args): return bind(lib,'SDL_'+name,ret,*args)
        self.error=f('GetError',S); self.quit=f('Quit',None)
        self.win=self.renderer=self.texture=None; self.device=0
        self.destroy_window=f('DestroyWindow',None,P); self.destroy_renderer=f('DestroyRenderer',None,P); self.destroy_texture=f('DestroyTexture',None,P)
        self.close_audio=f('CloseAudioDevice',None,U); self.clear=f('ClearQueuedAudio',None,U)
        self.poll=f('PollEvent',I,P); self.mouse=f('GetMouseState',U,C.POINTER(I),C.POINTER(I))
        self.keyboard=f('GetKeyboardState',C.POINTER(C.c_uint8),C.POINTER(I))
        self.flags=f('GetWindowFlags',U,P); self.title=f('SetWindowTitle',None,P,S)
        self.queue=f('QueueAudio',I,U,P,U); self.queued=f('GetQueuedAudioSize',U,U)
        self.update=f('UpdateTexture',I,P,P,P,I); self.copy=f('RenderCopy',I,P,P,P,P); self.present=f('RenderPresent',None,P)
        self.generation=core.status()[3]; self.frames=self.blocks=self.empty=self.highwater=0
        self.target=LATENCY[latency]*512; self.latency=latency
        self.resets=0; self.expected_empty=True; self.slot=0; self.next_title=0
        self.frame_max_ms=0.0
        self.key_fence=set(); self.key_ready=0.0
        self.held=False; self.recording=None; self.writer=None; self.capture_result=''; self.notice=''; self.focus=True
        self.require(f('Init',I,U)(0x30)==0)
        try:
            self.win=f('CreateWindow',P,S,I,I,I,I,U)(b'CYD VIBEWARE',0x2fff0000,0x2fff0000,640,480,0); self.require(self.win)
            self.renderer=f('CreateRenderer',P,P,I,U)(self.win,-1,0); self.require(self.renderer)
            self.texture=f('CreateTexture',P,P,U,I,I,I)(self.renderer,0x15151002,1,320,240); self.require(self.texture)
            want=AudioSpec(24000,0x8010 if sys.byteorder=='little' else 0x9010,2,0,256,0,0,None,None); got=AudioSpec()
            self.device=f('OpenAudioDevice',U,S,I,C.POINTER(AudioSpec),C.POINTER(AudioSpec),I)(None,0,C.byref(want),C.byref(got),0); self.require(self.device)
            if (got.freq,got.format,got.channels)!=(want.freq,want.format,want.channels): raise RuntimeError('audio format mismatch')
            # Present the initial frame while the audio device is still paused.
            self.render()
            self.fill(); f('PauseAudioDevice',None,U,I)(self.device,0)
        except BaseException:
            self.close(); raise

    def require(self, ok):
        if not ok: raise RuntimeError((self.error() or b'SDL error').decode(errors='replace'))

    def close(self):
        # Retire audio before any disk join or final capture serialization.
        try:
            if self.device: self.clear(self.device); self.close_audio(self.device); self.device=0
            if self.texture: self.destroy_texture(self.texture); self.texture=None
            if self.renderer: self.destroy_renderer(self.renderer); self.renderer=None
            if self.win: self.destroy_window(self.win); self.win=None
            self.quit()
        finally:
            self.finish_capture()
            if self.writer: self.writer.join(); self.writer=None

    def poll_capture(self):
        if self.writer and not self.writer.is_alive():
            self.writer.join(); self.writer=None; self.notice=self.capture_result

    def finish_capture(self):
        if self.recording is None: return
        # One bounded detached buffer; the writer never accesses native/SDL state.
        data=self.recording; self.recording=None
        path=self.capture_file; tmp=path.with_suffix(path.suffix+'.tmp')
        def write():
            try:
                with wave.open(str(tmp),'wb') as w:
                    w.setparams((2,2,24000,0,'NONE','not compressed')); w.writeframes(data)
                os.replace(tmp,path); self.capture_result='WAV saved'
            except (OSError,wave.Error) as e: self.capture_result=f'WAV save failed: {e}'
        self.notice='Saving WAV'
        try:
            writer=threading.Thread(target=write,name='vibeware-wav-writer')
            writer.start()
        except (RuntimeError,OSError,MemoryError) as e:
            self.capture_result=self.notice=f'WAV save failed: {e}'
            if not self.device: print(self.notice, file=sys.stderr)
            return
        self.writer=writer

    def clear_audio(self):
        # Inspect the old queue before clearing it. A preceding producer stall
        # must not disappear from diagnostics merely because a reset follows.
        if self.blocks and not self.expected_empty and not self.queued(self.device):
            self.empty+=1
        self.clear(self.device); self.resets+=1; self.expected_empty=True

    def panic(self):
        self.c.cancel(); self.held=False; self.clear_audio(); self.generation=self.c.status()[3]

    def slot_path(self):
        if self.slot==0: return self.preset_file
        return self.preset_file.with_name(f'{self.preset_file.stem}-{self.slot+1}{self.preset_file.suffix}')

    def save_slot(self):
        path=self.slot_path(); tmp=path.with_suffix(path.suffix+'.tmp')
        try:
            tmp.write_text(json.dumps(self.c.document()),encoding='utf-8'); os.replace(tmp,path); self.notice=f'Preset {self.slot+1} saved'
        except OSError as e: self.notice=str(e)

    def load_slot(self):
        try:
            path=self.slot_path()
            # Bound the bytes actually read, not a separate pre-read stat.
            with path.open('rb') as f: data=f.read(4097)
            if len(data)>4096: raise ValueError('oversized preset')
            self.notice=f'Preset {self.slot+1} loaded' if self.c.restore_document(json.loads(data.decode('utf-8'))) else 'Invalid preset refused'
        except RecursionError: self.notice='Invalid preset refused: nesting too deep'
        except (OSError,ValueError) as e: self.notice=str(e)

    def cycle_latency(self):
        modes=tuple(LATENCY); self.latency=modes[(modes.index(self.latency)+1)%len(modes)]; self.target=LATENCY[self.latency]*512; self.notice=f'Latency {self.latency}'

    def toggle_recording(self):
        if self.recording is not None: self.finish_capture()
        elif self.writer: self.notice='WAV writer busy'
        else: self.recording=bytearray(); self.notice='Recording digital mix'

    def consume_ui(self):
        event=self.c.ui_poll(); self.slot=event&3
        action=event>>8
        if action==1: self.save_slot()
        elif action==2: self.load_slot()
        elif action==3: self.cycle_latency()
        elif action==4: self.toggle_recording()

    def contact(self, down, x, y):
        self.c.contact(int(down),x//2,y//2)
        self.held=down
        self.consume_ui()

    def key(self, code):
        c=self.c; info=c.status()
        if 30<=code<=35: c.select(code-30)
        elif code==41 or code==16: self.panic()
        elif code==19:
            if info[0]!=4:
                c.commit_controls(); info=c.status(); c.preset((info[1]+1)%6)
        elif code==27: c.mix_toggle()
        elif 58<=code<=61:
            self.slot=code-58; self.c.ui_slot(self.slot); self.notice=f'Preset slot {self.slot+1}'
        elif code==62: self.cycle_latency()
        elif code in (9,45,46,47,48):
            settings=c.mix()[:4]
            if code==9: settings[1]=(settings[1]+1)%4
            elif code in (45,46): settings[0]=max(0,min(100,settings[0]+(5 if code==46 else -5)))
            else: settings[2]=max(0,min(100,settings[2]+(5 if code==48 else -5)))
            c.set_mix(settings)
        elif info[0]==5 and code in (4,54,55):
            # Relative commands are ordering barriers: incorporate any earlier
            # accepted native touch events before reading the current value.
            c.commit_controls()
            poly=c.poly(); settings=poly[:3]+[poly[7],poly[8]]
            if code==4: settings[3]=(settings[3]+1)%4
            else: settings[4]=max(60,min(240,settings[4]+(-5 if code==54 else 5)))
            c.set_poly(settings)
        elif code==21: c.mode(0 if info[4] else 1)
        elif code==5: c.mode(1 if info[4]==2 else 2)
        elif code==22: self.save_slot()
        elif code==15: self.load_slot()
        elif code==14: self.toggle_recording()

    def fill(self):
        c=self.c; g=c.status()[3]
        if g!=self.generation:
            self.clear_audio(); self.generation=g
        n=self.queued(self.device)
        if self.blocks and not n and not self.expected_empty: self.empty+=1
        self.expected_empty=False
        for _ in range(12):
            if n>=self.target: break
            c.block(c.pcm)
            self.require(self.queue(self.device,c.pcm,512)==0)
            if self.recording is not None:
                # At most two minutes of the digital mix; disk I/O off the producer.
                self.recording.extend(bytes(c.pcm))
                if len(self.recording)>=24000*4*120: self.finish_capture()
            n=self.queued(self.device); self.blocks+=1; self.highwater=max(self.highwater,n)

    def render(self):
        start=time.monotonic(); c=self.c
        profile=tuple(LATENCY).index(self.latency)
        queued=self.queued(self.device)//512 if self.device else 0
        runtime=(U*8)(queued,self.target//512,self.empty,self.resets,profile,int(self.recording is not None),int(self.writer is not None),self.frames)
        self.require(c.runtime_set(runtime))
        c.frame(c.rgb)
        self.require(self.update(self.texture,None,c.rgb,640)==0)
        self.require(self.copy(self.renderer,self.texture,None,None)==0); self.present(self.renderer)
        self.frames+=1
        self.frame_max_ms=max(self.frame_max_ms,(time.monotonic()-start)*1000)
        if start>=self.next_title:
            info=c.status(); mode=('LOCAL','MODELED AUX','MODELED BLACKOUT')[info[4]]; mix=c.mix()
            prefix='CTRL+' if info[0]==5 else ''
            self.title(self.win, f'{NAMES[info[0]]} | {GUIDES[info[0]]} | {mode} | {("DRY","WIDE","ECHO","SPACE")[mix[1]]} VOL {mix[0]} | X PAGE {prefix}F FX F1-F4 slot {self.slot+1} F5 {self.latency} {prefix}S/L {prefix}K record CTRL+A arp CTRL+,/. bpm ESC panic | {self.notice}'.encode())
            self.next_title=start+.20

    def run(self, smoke=False, stall_ms=0):
        event=(C.c_uint64*8)(); start=time.monotonic(); next_frame=start; stage=-1
        while True:
            self.poll_capture()
            for _ in range(16):
                if not self.poll(event): break
                raw=bytes(event); kind=struct.unpack_from('=I',raw)[0]
                if kind==0x100: return
                if smoke: continue
                if kind==0x200 and raw[12]==14:
                    # SDL_WINDOWEVENT_CLOSE must be authoritative even when
                    # SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE disables SDL_QUIT.
                    self.panic(); return
                if kind==0x200 and raw[12]==13:
                    self.focus=False; self.key_fence=set(NOTE_KEYS); self.panic()
                elif kind==0x200 and raw[12]==12:
                    # SDL can emit synthetic key-up/down during focus resync.
                    # Wait for a settled key-state snapshot; never rearm a held key.
                    self.focus=True; self.key_fence=set(NOTE_KEYS); self.key_ready=time.monotonic()+.080
                elif kind in (0x300,0x301):
                    code=struct.unpack_from('=i',raw,16)[0]
                    down=kind==0x300
                    ctrl=bool(struct.unpack_from('=H',raw,24)[0]&0xc0)
                    if not down:
                        if code in NOTE_KEYS:
                            self.c.poly_key(NOTE_KEYS[code],0)
                            if self.focus and time.monotonic()>=self.key_ready: self.key_fence.discard(code)
                        continue
                    if raw[13] or not self.focus: continue
                    if code in NOTE_KEYS and (code in self.key_fence or time.monotonic()<self.key_ready): continue
                    poly=self.c.status()[0]==5
                    if code in NOTE_KEYS and not ctrl:
                        self.c.poly_key(NOTE_KEYS[code],1)
                        if poly: continue
                    if code==20: return
                    self.key(code)
                elif kind in (0x401,0x402) and raw[16]==1:
                    x,y=struct.unpack_from('=ii',raw,20)
                    if kind==0x402 or self.focus: self.contact(kind==0x401,x,y)
                elif kind==0x400 and self.held and self.focus:
                    x,y=struct.unpack_from('=ii',raw,20); self.contact(True,x,y)
            now=time.monotonic()
            if smoke:
                n=min(6,int((now-start)/0.75))
                if n!=stage:
                    self.contact(False,0,0); self.c.cancel(); self.contact(False,0,0)
                    if n==6: break
                    self.c.select(n); self.contact(False,0,0)
                    if n==1: self.contact(True,40,450); self.fill(); self.contact(False,0,0)
                    stage=n
                if n==5: self.contact(True,100+int((now-start)*80)%300,350)
                elif n!=1: self.contact(True,100+int((now-start)*80)%300,180)
            elif self.focus:
                # Release-only reconciliation. Never generate a note from polling.
                length=I(); keys=self.keyboard(C.byref(length))
                if keys:
                    for code,note in NOTE_KEYS.items():
                        if code<length.value and not keys[code]:
                            self.c.poly_key(note,0)
                            if now>=self.key_ready: self.key_fence.discard(code)
                x,y=I(),I(); down=bool(self.mouse(C.byref(x),C.byref(y))&1)
                if not down: self.contact(False,0,0)
                elif self.held: self.contact(True,x.value,y.value)
            self.fill()
            if now>=next_frame:
                self.render()
                if smoke and stall_ms: time.sleep(stall_ms/1000)
                self.fill(); next_frame=now+1/30
            time.sleep(.001)
        self.fill()
        print(f'SDL dummy: {self.blocks} stereo blocks, {self.frames} frames, queue highwater {self.highwater} bytes, unplanned empty observations {self.empty}, intentional resets {self.resets}, max frame {self.frame_max_ms:.3f} ms, latency {self.latency}, injected stall {stall_ms} ms')
        assert self.frames>45 and self.blocks>400 and self.highwater<=self.target+512


def main():
    p=argparse.ArgumentParser(); p.add_argument('--library',default=str(Path(__file__).resolve().parent/('playable.dll' if os.name=='nt' else 'libplayable.so')))
    p.add_argument('--preset',default='vibeware-preset.json'); p.add_argument('--capture',default='vibeware-capture.wav'); p.add_argument('--smoke',action='store_true'); p.add_argument('--latency',choices=LATENCY,default='balanced'); p.add_argument('--stall-ms',type=int,default=0); a=p.parse_args()
    if a.stall_ms and (not a.smoke or not 0<=a.stall_ms<=40): p.error('--stall-ms requires --smoke and 0..40 ms')
    if a.smoke: os.environ['SDL_VIDEODRIVER']='dummy'; os.environ['SDL_AUDIODRIVER']='dummy'
    c=Core(a.library); player=None
    try:
        player=Player(c,a.preset,a.capture,a.latency); player.run(a.smoke,a.stall_ms)
    finally:
        try:
            if player: player.close()
        finally: c.close()


if __name__=='__main__': main()
