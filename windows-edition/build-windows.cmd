@echo off
rem Builds Gridlock02.exe from gridlock.cpp and its headers.
rem Uses g++ (MSYS2 / MinGW-w64) if there is one, else Zig 0.15.2.
setlocal
cd /d "%~dp0"
set LIBS=-lopengl32 -lgdiplus -lgdi32 -luser32 -lwinmm -lmfplat -lmfuuid -lole32 -loleaut32 -lshell32 -lwinhttp -lbcrypt -ld3d11 -ldxgi
set GXX=
for %%D in (D:\msys64\mingw64\bin C:\msys64\mingw64\bin) do if not defined GXX if exist "%%D\g++.exe" set "GXX=%%D"
if defined GXX set "PATH=%GXX%;%PATH%"
where g++ >nul 2>&1 && goto gnu
where zig >nul 2>&1 && goto zig
echo No compiler found. Install MSYS2 with mingw-w64-x86_64-gcc, or Zig 0.15.2, and try again.
exit /b 1
:gnu
echo Building with g++. This takes two to four minutes...
g++ -std=c++17 -O2 -g0 -static -Wl,--stack,16777216 -Wa,-mbig-obj gridlock.cpp -o Gridlock02.exe %LIBS%
if errorlevel 1 exit /b 1
goto done
:zig
echo Building with Zig. This takes a few minutes...
zig c++ -target x86_64-windows-gnu -std=c++17 -O2 -g0 -fno-sanitize=all -Wl,--stack,16777216 gridlock.cpp -o Gridlock02.exe %LIBS%
if errorlevel 1 exit /b 1
:done
echo Build finished: %~dp0Gridlock02.exe
