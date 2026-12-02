"""HYBRID093: single-owner Tk instrument, SDL2 copied PCM queue (no callback)."""
import argparse
import ctypes as C
import ctypes.util
import os
from pathlib import Path
import sys
import time
import tkinter as tk
import traceback

BLOCK = 128
BYTES = BLOCK * 2
RATE = 24000
LIMIT = 3 * BYTES
HERE = Path(__file__).resolve().parent


def bind(lib, name, result, *args):
    f = getattr(lib, name)
    f.restype, f.argtypes = result, list(args)
    return f


class Foreground:
    """Windows activation is not the same as Tk's cached keyboard focus."""
    def __init__(self):
        self.native = os.name == 'nt'
        if self.native:
            user32 = C.WinDLL('user32', use_last_error=True)
            self.get = bind(user32, 'GetForegroundWindow', C.c_void_p)
            self.ancestor = bind(user32, 'GetAncestor', C.c_void_p, C.c_void_p, C.c_uint)
            self.set = bind(user32, 'SetForegroundWindow', C.c_int, C.c_void_p)

    def identity(self, widget):
        if self.native:
            return self.ancestor(widget.winfo_id(), 2)  # GA_ROOT: Tk wrapper HWND
        return widget.winfo_toplevel()

    def owner(self, root):
        if self.native:
            return self.get()
        try:
            focus = root.focus_displayof()
            return focus.winfo_toplevel() if focus is not None else None
        except (tk.TclError, KeyError):
            return None

    def inside(self, root):
        owner = self.owner(root)
        return owner is not None and owner == self.identity(root)

    def request(self, widget):
        # Replay only: request a real activation and verify it separately.
        widget.lift()
        widget.focus_force()
        if self.native:
            return bool(self.set(self.identity(widget)))
        return True


class Core:
    def __init__(self, path):
        lib = C.CDLL(str(path))
        ptr, uint = C.c_void_p, C.c_uint
        self.destroy = bind(lib, 'spectral_destroy', None, ptr)
        self.touch = bind(lib, 'spectral_touch', C.c_int, ptr, uint, uint, uint, uint)
        self.release = bind(lib, 'spectral_release', None, ptr)
        self.pump = bind(lib, 'spectral_pump', None, ptr)
        self.render = bind(lib, 'spectral_render', C.c_int, ptr, C.POINTER(C.c_int16), uint)
        self.stat = bind(lib, 'spectral_stat', C.c_uint32, ptr, uint)
        self.h = bind(lib, 'spectral_create', ptr)()
        if not self.h:
            raise MemoryError('spectral_create')

    def close(self):
        if self.h:
            self.destroy(self.h)
            self.h = None


class Spec(C.Structure):
    _fields_ = [('freq', C.c_int), ('format', C.c_uint16), ('channels', C.c_uint8),
                ('silence', C.c_uint8), ('samples', C.c_uint16), ('padding', C.c_uint16),
                ('size', C.c_uint32), ('callback', C.c_void_p), ('userdata', C.c_void_p)]


class Audio:
    def __init__(self, path):
        self.lib = lib = C.CDLL(path)
        u32, ptr = C.c_uint32, C.c_void_p
        err = bind(lib, 'SDL_GetError', C.c_char_p)
        self.quit = bind(lib, 'SDL_QuitSubSystem', None, u32)
        self.close_device = bind(lib, 'SDL_CloseAudioDevice', None, u32)
        self.pause = bind(lib, 'SDL_PauseAudioDevice', None, u32, C.c_int)
        self.queued = bind(lib, 'SDL_GetQueuedAudioSize', u32, u32)
        self.clear = bind(lib, 'SDL_ClearQueuedAudio', None, u32)
        self.queue = bind(lib, 'SDL_QueueAudio', C.c_int, u32, ptr, u32)
        if bind(lib, 'SDL_InitSubSystem', C.c_int, u32)(16) != 0:
            raise RuntimeError(err().decode(errors='replace'))
        fmt = 0x8010 if sys.byteorder == 'little' else 0x9010
        want, got = Spec(RATE, fmt, 1, 0, BLOCK, 0, 0, None, None), Spec()
        self.device = bind(lib, 'SDL_OpenAudioDevice', u32, C.c_char_p, C.c_int,
                           C.POINTER(Spec), C.POINTER(Spec), C.c_int)(None, 0, C.byref(want), C.byref(got), 0)
        if not self.device or (got.freq, got.format, got.channels) != (RATE, fmt, 1):
            msg = err().decode(errors='replace')
            self.close()
            raise RuntimeError('24 kHz mono S16 device unavailable: ' + msg)
        self.pause(self.device, 0)

    def close(self):
        if self.device:
            self.pause(self.device, 1)
            self.clear(self.device)
            self.close_device(self.device)
            self.device = 0
        self.quit(16)


class App:
    def __init__(self, root, core, audio):
        self.root, self.core, self.audio = root, core, audio
        self.held = False
        self.running = True
        self.trace_focus = False
        self.focus_pending = False
        self.foreground = Foreground()
        self.blocks = self.peak_queue = self.empty_polls = 0
        self.last = (128, 128)
        self.buf = (C.c_int16 * BLOCK)()
        self.pitch, self.level = tk.IntVar(value=94), tk.IntVar(value=160)
        root.title('VIBEWARE / Spectral Morph — local experimental instrument')
        root.configure(bg='#17212b')
        self.pad = tk.Canvas(root, width=320, height=240, bg='#202f3b', highlightthickness=0)
        self.pad.pack(padx=12, pady=12)
        for x in range(40, 320, 40):
            self.pad.create_line(x, 0, x, 240, fill='#394b58')
        for y in range(40, 240, 40):
            self.pad.create_line(0, y, 320, y, fill='#394b58')
        self.pad.create_text(8, 8, text='TIMBRE  →', anchor='nw', fill='white')
        self.pad.create_text(8, 232, text='MODULATION  ↑', anchor='sw', fill='white')
        self.dot = self.pad.create_oval(0, 0, 0, 0, fill='#66e4cf', outline='white', state='hidden')
        self.pad.bind('<ButtonPress-1>', self.down)
        self.pad.bind('<B1-Motion>', self.move)
        root.bind_all('<ButtonRelease-1>', self.up, add='+')
        root.bind('<FocusOut>', self.focus_out, add='+')
        root.bind('<Escape>', self.up)
        for label, var, lo, hi in [('Pitch (Hz)', self.pitch, 45, 180), ('Level', self.level, 0, 256)]:
            tk.Scale(root, label=label, variable=var, from_=lo, to=hi, orient='horizontal',
                     length=300, command=lambda _: self.update_controls()).pack()
        tk.Button(root, text='MUTE / CANCEL', command=self.up).pack(pady=5)
        self.wave = tk.Canvas(root, width=320, height=80, bg='#101a22', highlightthickness=0)
        self.wave.pack(padx=12, pady=6)
        self.line = self.wave.create_line(0, 40, 320, 40, fill='#66e4cf', width=2)
        self.status = tk.Label(root, text='Local • no radio', bg='#17212b', fg='white')
        self.status.pack(pady=5)
        root.protocol('WM_DELETE_WINDOW', self.stop)
        self.pump()
        self.visual()

    def update_controls(self):
        if self.held:
            if not self.core.touch(self.core.h, *self.last, self.pitch.get(), self.level.get()):
                self.up()

    def down(self, event):
        self.pad.focus_set()
        self.held = True
        self.pad.grab_set()
        self.move(event)

    def move(self, event):
        if not self.held:
            return
        x, y = max(0, min(319, event.x)), max(0, min(239, event.y))
        self.last = (x * 255 // 319, 255 - y * 255 // 239)
        self.pad.coords(self.dot, x-6, y-6, x+6, y+6)
        self.pad.itemconfigure(self.dot, state='normal')
        self.update_controls()

    def focus_out(self, event):
        # Toplevel bindtags also receive descendant FocusOut events. Let Tk
        # finish the transfer before deciding whether the instrument lost focus.
        if self.trace_focus:
            print(f'TRACE focus-out widget={event.widget} held={self.held}', flush=True)
        if not self.focus_pending:
            self.focus_pending = True
            self.root.after_idle(self.check_focus)

    def check_focus(self):
        self.focus_pending = False
        if not self.running:
            return
        inside = self.foreground.inside(self.root)
        if self.trace_focus:
            print(f'TRACE focus-settled owner={self.foreground.owner(self.root)} '
                  f'inside={inside} held={self.held}', flush=True)
        if not inside:
            self.up()

    def up(self, event=None):
        self.held = False
        self.core.release(self.core.h)
        self.pad.itemconfigure(self.dot, state='hidden')
        if self.pad.grab_current() == self.pad:
            self.pad.grab_release()

    def pump(self):
        if not self.running:
            return
        # Win32 can retain Tk's last focused child after activation leaves.
        # Poll only while sounding; a missing foreground is not admission.
        if self.held and self.foreground.native and not self.foreground.inside(self.root):
            self.up()
        self.core.pump(self.core.h)
        n = self.audio.queued(self.audio.device)
        self.empty_polls += int(n == 0)
        # Only this thread queues; SDL consumes. At most three fixed blocks per poll.
        for _ in range(3):
            if n + BYTES > LIMIT:
                break
            if not self.core.render(self.core.h, self.buf, BLOCK) or self.audio.queue(self.audio.device, self.buf, BYTES):
                self.stop()
                raise RuntimeError('PCM render/queue failed')
            self.blocks += 1
            n += BYTES
            self.peak_queue = max(self.peak_queue, n)
        self.root.after(2, self.pump)

    def visual(self):
        if not self.running:
            return
        pts = [v for i, s in enumerate(self.buf) for v in (i * 319 / 127, 40 - s * 39 / 32768)]
        self.wave.coords(self.line, *pts)
        self.status.configure(text=f'Local only | spectra {self.core.stat(self.core.h, 0)} | expired {self.core.stat(self.core.h, 1)}')
        self.root.after(33, self.visual)

    def stop(self):
        if self.running:
            self.up()
            self.running = False
            self.root.quit()


def smoke(app):
    # Tk actual widget event path; dummy SDL sink consumes real PCM, not hardware.
    root, pad, core = app.root, app.pad, app.core
    start = time.monotonic()
    checks = []
    app.trace_focus = True
    # Establish a real focus owner for repeatable synthetic input. The first
    # press moves focus from the toplevel to its pad (not out of the app).
    root.update_idletasks()
    app.foreground.request(root)
    other = tk.Toplevel(root)
    other.title('Focus-loss replay target')
    other.geometry('140x60+0+0')
    other.withdraw()

    initial_owner = False

    def press():
        nonlocal initial_owner
        initial_owner = app.foreground.inside(root)
        print(f'TRACE initial activation={initial_owner} owner={app.foreground.owner(root)}', flush=True)
        pad.event_generate('<ButtonPress-1>', x=40, y=180)

    def move():
        checks.append(('press sounds', initial_owner and bool(core.stat(core.h, 2)) and any(app.buf)))
        pad.event_generate('<B1-Motion>', x=270, y=40)

    def release():
        checks.append(('move recomputes', core.stat(core.h, 0) >= 2))
        pad.event_generate('<ButtonRelease-1>', x=350, y=250)

    def muted():
        checks.append(('release silent', not core.stat(core.h, 2) and not any(app.buf)))
        pad.event_generate('<ButtonPress-1>', x=120, y=90)

    def cancel():
        checks.append(('repress sounds', bool(core.stat(core.h, 2)) and any(app.buf)))
        other.deiconify()
        other.update_idletasks()
        print(f'TRACE external request={app.foreground.request(other)} '
              f'target={app.foreground.identity(other)}', flush=True)

    def finish():
        external = app.foreground.inside(other) and not app.foreground.inside(root)
        print(f'TRACE external activation={external} owner={app.foreground.owner(root)}', flush=True)
        checks.append(('focus cancel silent', external and not app.held and not core.stat(core.h, 2) and not any(app.buf)))
        checks.append(('bounded queue', 0 < app.peak_queue <= LIMIT and app.blocks > 0))
        print(f'TRACE final focus={root.focus_displayof()} held={app.held} spectra={core.stat(core.h, 0)} expired={core.stat(core.h, 1)}', flush=True)
        print(f'blocks={app.blocks} queue_peak={app.peak_queue} empty_polls={app.empty_polls} seconds={time.monotonic()-start:.3f}')
        for name, ok in checks:
            print(('PASS ' if ok else 'FAIL ') + name)
        app.smoke_ok = all(ok for _, ok in checks)
        app.stop()

    for ms, action in [(50, press), (200, move), (350, release), (450, muted), (600, cancel), (750, finish)]:
        root.after(ms, action)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--core', type=Path, default=HERE / ('spectral.dll' if os.name == 'nt' else 'libspectral.so'))
    parser.add_argument('--sdl', default=os.environ.get('SDL2_LIBRARY') or (str(HERE / 'SDL2.dll') if os.name == 'nt' else C.util.find_library('SDL2-2.0')))
    parser.add_argument('--smoke', action='store_true')
    args = parser.parse_args()
    if not args.sdl:
        parser.error('SDL2 runtime not found; set --sdl')
    if args.smoke:
        os.environ['SDL_AUDIODRIVER'] = 'dummy'
    core = Core(args.core.resolve())
    audio = root = None
    try:
        audio = Audio(args.sdl)
        root = tk.Tk()
        callback_failed = False

        def callback_exception(exc_type, value, tb):
            # Tk reports scheduled callback exceptions instead of propagating
            # them through mainloop. Latch failure before leaving the loop.
            nonlocal callback_failed
            callback_failed = True
            try:
                traceback.print_exception(exc_type, value, tb)
            finally:
                root.quit()

        root.report_callback_exception = callback_exception
        app = App(root, core, audio)
        if args.smoke:
            app.smoke_ok = False
            smoke(app)
        root.mainloop()
        return int(callback_failed or (args.smoke and not app.smoke_ok))
    finally:
        if audio:
            audio.close()
        core.close()
        if root:
            root.destroy()


if __name__ == '__main__':
    sys.exit(main())
