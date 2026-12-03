#!/usr/bin/env sh
# ClaudeBar for Windows · (c) 2026 Emilly Budri · MIT License · https://github.com/MichelleBudri/my-claude-bar
set -eu
cd "$(dirname "$0")"
mkdir -p dist
zig c++ -target x86_64-windows-gnu -std=c++17 -O2 -s -municode -fno-exceptions -fno-rtti -static \
    -Wall -Wextra -Wl,--subsystem,windows \
    -o dist/ClaudeBar.exe src/main.cpp src/usage.cpp src/json.cpp src/icon.cpp res/claudebar.rc \
    -ld2d1 -ldwrite -lwindowscodecs -lole32 -luser32 -lgdi32 -lshell32 -lwinhttp -ladvapi32
echo "dist/ClaudeBar.exe"
