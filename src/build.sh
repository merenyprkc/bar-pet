#!/bin/sh
# MinGW-w64: on Windows (MSYS2) drop the x86_64-w64-mingw32- prefix
set -e
P=${P-x86_64-w64-mingw32-}
${P}windres app.rc -O coff -o app.res
${P}gcc -O2 -s -Wall -Wno-misleading-indentation -municode -mwindows -static -o bar-pet.exe main.c world.c art.c app.res -lgdi32 -lcomctl32 -luser32 -lshell32
