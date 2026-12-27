#!/bin/sh
# Linux: sudo apt install g++-mingw-w64-x86-64 nsis
set -e
(cd src && x86_64-w64-mingw32-windres app.rc ../res.o)
x86_64-w64-mingw32-g++ -O2 -s -static -mwindows -DUNICODE -D_UNICODE src/app.cpp res.o -o SppModdingTool.exe \
  -lgdiplus -lcomctl32 -lcomdlg32 -lole32 -lshell32 -lgdi32 -luuid -luxtheme -ldwmapi -ladvapi32 -lwinhttp
makensis -INPUTCHARSET UTF8 setup.nsi
