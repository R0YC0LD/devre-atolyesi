#!/usr/bin/env bash
# Geliştirme derlemesi. Araç yolları docs/DERLEME.md içinde açıklanır.
set -e
: "${MINGW:=$(cygpath "$LOCALAPPDATA")/Programs/octave-dl/x/octave-9.4.0-w64/mingw64}"
: "${NGSPICE:=$(cygpath "$LOCALAPPDATA")/Programs/KiCad/10.0/bin/ngspice.dll}"
: "${NINJA:=/c/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe}"
: "${CIKTI:=$HOME/devre-araclar/build}"
kok="$(cd "$(dirname "$0")/.." && pwd)"
export PATH="$MINGW/bin:$MINGW/qt6/bin:$PATH"
if [ ! -f "$CIKTI/build.ninja" ]; then
    "/c/Program Files/CMake/bin/cmake.exe" -S "$(cygpath -m "$kok")" -B "$(cygpath -m "$CIKTI")" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_MAKE_PROGRAM="$(cygpath -m "$NINJA")" \
        -DCMAKE_CXX_COMPILER="$(cygpath -m "$MINGW/bin/g++.exe")" \
        -DCMAKE_RC_COMPILER="$(cygpath -m "$MINGW/bin/windres.exe")" \
        -DDEVRE_QT_DIR="$(cygpath -m "$MINGW/qt6")" -DDEVRE_NGSPICE_DLL="$(cygpath -m "$NGSPICE")"
fi
"$NINJA" -C "$(cygpath -m "$CIKTI")" "$@"
