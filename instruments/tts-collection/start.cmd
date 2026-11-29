@echo off
setlocal
pushd "%~dp0"
:menu
cls
echo CYD TTS FOUR-INSTRUMENT COLLECTION -- Draft/HOLD
echo Close one instrument before starting the next.
echo 1 VOCALIS
echo 2 PHONOGRID
echo 3 XENOLALIA
echo 4 SPECTRAL MOUTH
echo Q Quit
choice /C 1234Q /N /M "Choose instrument: "
if errorlevel 5 goto done
if errorlevel 4 goto spectral
if errorlevel 3 goto xeno
if errorlevel 2 goto grid
if errorlevel 1 goto vocal
goto done
:vocal
vocalis_windows.exe
goto check
:grid
phonogrid_windows.exe
goto check
:xeno
xenolalia_windows.exe
goto check
:spectral
spectral_mouth_windows.exe
:check
if errorlevel 78 goto failed
if errorlevel 77 (
  echo No audio endpoint. Offline WAVs remain available.
  pause
  goto menu
)
if errorlevel 1 goto failed
goto menu
:failed
echo Instrument returned a failure. Stop the collection and retain diagnostic output.
pause
:done
popd
endlocal
