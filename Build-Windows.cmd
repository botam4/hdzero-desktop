@echo off
cd /d "%~dp0"
wsl.exe -d Ubuntu-24.04 -- bash -o pipefail -c "(sudo apt-get update && sudo apt-get install -y $(cat desktop/dependencies.txt) && bash desktop/build.sh) 2>&1 | tee build.log"
if errorlevel 1 (
  echo Build failed. See build.log in this folder.
  type build.log
) else (
  echo Build complete. Open dist\FpvDesktop.exe
)
pause
