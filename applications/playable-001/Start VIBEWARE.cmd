@echo off
setlocal
cd /d "%~dp0"
if not exist "runtime\python.exe" (
  echo Packaged Python runtime missing. Extract the complete evaluator ZIP.
  exit /b 1
)
"runtime\python.exe" -I -B -S "player.py" %*
if errorlevel 1 pause
