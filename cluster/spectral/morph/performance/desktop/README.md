# HYBRID093 — interactive spectral morph, Draft/HOLD

Single-thread-owned desktop experiment of the exact corrected HYBRID092 Panel (`03ce4b5f205e735f335b643ba46c82313a7ab015`). Original Tk gesture UI and SDL2 queued PCM sink; actual C++ Panel/Voice. No shared Platform changes, wireless connection, or CYD output activation. Local-only. No audio callback, no network or display access from SDL's audio thread; SDL copies blocks. Up to 3 x 128 signed-16 mono samples in the application queue (768 B / 16 ms at 24 kHz); backend device buffering is additional and unmeasured. Queue empty polls are not proven hardware underruns. One bounded 26-step spectral control dispatch per GUI poll. No hard real-time guarantees.

## Run

Linux (Python 3 with Tk and SDL2 runtime installed), from this directory:

    g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fPIC -shared core.cpp -o libspectral.so
    python3 play.py

Windows source build (x64 MSVC Developer Command Prompt, x64 Python with Tk, compatible x64 SDL2.dll supplied by your installed SDL2 runtime):

    cl /nologo /std:c++17 /EHsc /O2 /LD core.cpp /link /OUT:spectral.dll
    python play.py --sdl C:\path\to\SDL2.dll

No SDL DLL redistributed here. Windows build/launch not run in this invocation. No physical audio tested. For Linux automated replay with a virtual display and SDL dummy device:

    xvfb-run -a python3 play.py --smoke

Hold the XY pad to play; horizontal alters harmonic distribution, vertical alters phase modulation. Drag while held, then release to fade. Pitch and level are independent settings; select before the next press. Escape, focus loss, or MUTE cancels. Closing clears the software queue and closes the device. The plotted waveform comes from actual generated PCM, not a synthetic visualization. This is a new desktop-only source donor, not an independently accepted or owner-ready Windows binary package.
