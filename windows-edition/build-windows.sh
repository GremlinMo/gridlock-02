#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
"${ZIG:-zig}" c++ -target x86_64-windows-gnu -std=c++17 -O2 -g0 -fno-sanitize=all -Wl,--stack,16777216 gridlock.cpp -o Gridlock02.exe -lopengl32 -lgdiplus -lgdi32 -luser32 -lwinmm -lmfplat -lmfuuid -lole32 -loleaut32 -lshell32 -lwinhttp -lbcrypt -ld3d11 -ldxgi
