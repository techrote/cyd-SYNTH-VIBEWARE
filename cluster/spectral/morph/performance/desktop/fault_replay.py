"""Real Tk/SDL dummy/C++ replay; inject only the chosen failing return value."""
import os
import sys

import play


def main():
    mode, core_path = sys.argv[1:]
    assert mode in ('queue', 'render', 'normal', 'smoke-queue', 'smoke-render')
    target = mode.removeprefix('smoke-')
    os.environ['SDL_AUDIODRIVER'] = 'dummy'
    state = dict(nonzero=0, faults=0, audio_closed=False, core_closed=False, timeout=False)
    original_audio, original_core, original_app = play.Audio, play.Core, play.App

    class Audio(original_audio):
        def __init__(self, path):
            super().__init__(path)
            queue = self.queue

            def wrapped(device, buf, size):
                if target == 'queue' and state['nonzero'] >= 3:
                    state['faults'] += 1
                    return -1
                rc = queue(device, buf, size)
                if rc == 0 and any(buf):
                    state['nonzero'] += 1
                return rc

            self.queue = wrapped

        def close(self):
            super().close()
            state['audio_closed'] = not self.device

    class Core(original_core):
        def __init__(self, path):
            super().__init__(path)
            render = self.render

            def wrapped(handle, buf, count):
                if target == 'render' and state['nonzero'] >= 3:
                    state['faults'] += 1
                    return 0
                return render(handle, buf, count)

            self.render = wrapped

        def close(self):
            super().close()
            state['core_closed'] = self.h is None

    class App(original_app):
        def __init__(self, root, core, audio):
            super().__init__(root, core, audio)
            if not mode.startswith('smoke-'):
                root.update_idletasks()
                root.focus_force()
                root.after(50, lambda: self.pad.event_generate('<ButtonPress-1>', x=90, y=140))
            if target == 'normal':
                root.after(300, self.stop)

            def timeout():
                state['timeout'] = True
                self.stop()

            root.after(3000, timeout)

    play.Audio, play.Core, play.App = Audio, Core, App
    sys.argv = ['play.py', '--core', core_path] + (['--smoke'] if mode.startswith('smoke-') else [])
    rc = play.main()
    expected = 0 if target == 'normal' else 1
    ok = (rc == expected and state['nonzero'] >= 3 and state['faults'] == expected
          and state['audio_closed'] and state['core_closed'] and not state['timeout'])
    print(f'{mode}: rc={rc} expected={expected} {state} {"PASS" if ok else "FAIL"}')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
