#!/bin/bash
# The Windows preview: the same programs for a PC, with an invented card. Nothing of it runs on the console.
# Usage: tools/make_preview.sh <folder with SDL2-*, SDL2_image-* and SDL2_ttf-* "devel mingw" packages from github.com/libsdl-org, unpacked>
# Needs g++-mingw-w64-x86-64. Makes dist/swiiSU, dist/out/swiiSU-PC-preview.zip and dist/out/swiiSU-source.zip.
set -e
cd "$(dirname "$0")/.."; SDK=$1; V=$(sed -n 's/.*SWU_VERSION "\(.*\)".*/\1/p' source/version.hpp); O=dist/swiiSU; rm -rf dist; mkdir -p $O dist/out dist/obj
I=""; L=""; for p in SDL2- SDL2_image- SDL2_ttf-; do d=$(ls -d $SDK/$p[0-9]*/x86_64-w64-mingw32 | tail -1); I="$I -I$d/include -I$d/include/SDL2"; L="$L -L$d/lib"; cp $d/bin/*.dll $O/; done
CXX="x86_64-w64-mingw32-g++-posix -std=c++17 -O2 -s -Isource $I"; END="$L -lmingw32 -lSDL2main -lSDL2_image -lSDL2_ttf -lSDL2 -lwininet -lws2_32 -lcrypt32 -lole32 -lshell32 -mwindows -static-libgcc -static-libstdc++"
icon() { python3 - "$1" dist/obj/$2.ico <<'PY'
import sys; from PIL import Image
Image.open(sys.argv[1]).convert('RGBA').save(sys.argv[2], sizes=[(16,16),(32,32),(48,48),(256,256)])
PY
echo "1 ICON \"dist/obj/$2.ico\"" > dist/obj/$2.rc; x86_64-w64-mingw32-windres dist/obj/$2.rc dist/obj/$2.res.o; }
icon icon.jpg swiiSU; $CXX source/*.cpp dist/obj/swiiSU.res.o $END -o $O/swiiSU.exe
TOOL=$(ls source/*.cpp | grep -v -E '/(main|saves|online|clip|receive)\.cpp')
bash tools/get_wolfssl.sh; for f in $(cat apps/syncsu/wolfssl.txt); do echo "x86_64-w64-mingw32-gcc-posix -O2 -w -c -DWOLFSSL_USER_SETTINGS -Ithird/wolfssl -Iapps/syncsu third/wolfssl/$f -o dist/obj/wolf-$(basename $f .c).o"; done | xargs -P"$(nproc)" -I{} sh -c "{}"
for a in flipsu:flipSU boost:boostSU cheatsu:cheatSU logbook:Logbook tico:tico-nect updates:swiiSU-UPDATER filesu:fileSU syncsu:syncSU; do n=${a%%:*}; t=${a#*:}; more=""; [ $n = flipsu ] && more=source/clip.cpp; [ $n = updates ] && more=source/receive.cpp; [ $n = syncsu ] && more="source/receive.cpp dist/obj/wolf-*.o -DWOLFSSL_USER_SETTINGS -Ithird/wolfssl -Iapps/syncsu"; icon apps/$n/icon.jpg $n; $CXX -DSWU_TOOL $TOOL $more apps/$n/*.cpp dist/obj/$n.res.o $END -o "$O/$t.exe"; done
cp -r romfs demo_sd $O/; mkdir -p $O/demo_save; cp quality/home.cfg $O/demo_save/swiisu.cfg; python3 tools/make_standins.py $O/demo_sd $O/demo_save/swiisu.cfg; cp "$(x86_64-w64-mingw32-g++-posix -print-file-name=libwinpthread-1.dll)" $O/; sed "s/@VERSION@/$V/" tools/preview_readme.txt > $O/README.txt; rm -rf dist/obj
(cd dist && zip -qr9 out/swiiSU-PC-preview.zip swiiSU); git ls-files -z -c -o --exclude-standard | grep -zv '^dist/' | xargs -0 zip -q9 dist/out/swiiSU-source.zip; ls -la dist/out
