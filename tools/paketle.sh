#!/usr/bin/env bash
# Taşınabilir paketi üretir. Önce tools/derle.sh çalışmış olmalıdır.
set -e
: "${MINGW:=$(cygpath "$LOCALAPPDATA")/Programs/octave-dl/x/octave-9.4.0-w64/mingw64}"
: "${CIKTI:=$HOME/devre-araclar/build}"
kok="$(cd "$(dirname "$0")/.." && pwd)"
surum=$(sed -n 's/^project(DevreAtolyesi VERSION \([0-9.]*\).*/\1/p' "$kok/CMakeLists.txt")
hedef="$kok/dagitim/DevreAtolyesi-$surum"
rm -rf "$hedef" "$hedef.zip"
mkdir -p "$hedef"/{platforms,styles,iconengines,imageformats,licenses,examples}

cp "$CIKTI"/bin/{DevreAtolyesi.exe,cozucu.exe,ngspice.dll} "$hedef/"
cp "$MINGW"/qt6/bin/Qt6{Core,Gui,Widgets,Svg}.dll "$hedef/"
cp "$MINGW"/bin/{icudt74,icuin74,icuuc74,libbz2,libdouble-conversion,libfreetype-6,libgcc_s_seh-1,libpcre2-16-0,libpng16-16,libstdc++-6,libwinpthread-1,libz,libzstd}.dll "$hedef/"
cp "$MINGW/qt6/plugins/platforms/qwindows.dll" "$hedef/platforms/"
cp "$MINGW/qt6/plugins/styles/qwindowsvistastyle.dll" "$hedef/styles/"
cp "$MINGW/qt6/plugins/iconengines/qsvgicon.dll" "$hedef/iconengines/"
cp "$MINGW/qt6/plugins/imageformats/qsvg.dll" "$hedef/imageformats/"
cp "$kok"/examples/*.devreatolyesi "$kok"/examples/*.cir "$hedef/examples/"
cp "$kok"/packaging/licenses/*.txt "$hedef/licenses/"
cp "$kok/THIRD_PARTY_NOTICES.md" "$kok/docs/KULLANIM-KILAVUZU.md" "$kok/docs/SURUM-NOTLARI.md" "$hedef/"

(cd "$hedef" && find . -name '*.dll' -o -name '*.exe' | sort | while read -r f; do
    printf '%s  %10s  %s\n' "$(sha256sum "$f" | cut -c1-64)" "$(stat -c %s "$f")" "${f#./}"
done) > "$hedef/DLL-LISTESI.txt"

powershell.exe -NoProfile -Command "Compress-Archive -LiteralPath '$(cygpath -w "$hedef")' -DestinationPath '$(cygpath -w "$hedef.zip")'"
du -sh "$hedef" "$hedef.zip"
