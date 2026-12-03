@echo off
rem ClaudeBar for Windows - (c) 2026 Emilly Budri - MIT License - https://github.com/MichelleBudri/my-claude-bar
setlocal
cd /d "%~dp0"
if not exist dist mkdir dist
zig c++ -target x86_64-windows-gnu -std=c++17 -O2 -s -municode -fno-exceptions -fno-rtti -static ^
    -Wall -Wextra -Wl,--subsystem,windows ^
    -o dist\ClaudeBar.exe src\main.cpp src\usage.cpp src\json.cpp src\icon.cpp res\claudebar.rc ^
    -ld2d1 -ldwrite -lwindowscodecs -lole32 -luser32 -lgdi32 -lshell32 -lwinhttp -ladvapi32
if errorlevel 1 exit /b 1
echo dist\ClaudeBar.exe
