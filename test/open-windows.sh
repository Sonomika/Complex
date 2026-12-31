#!/bin/sh
# Opens the Windows build in a small host under Wine, twice. Must print "opens" before a build is sent to anyone.
pgrep Xvfb > /dev/null || { setsid nohup Xvfb :99 -screen 0 1200x800x24 > /dev/null 2>&1 < /dev/null & sleep 2; }
cd "$(dirname "$0")/.." || exit 1
d=$(mktemp -d)
x86_64-w64-mingw32-g++-posix -O1 -w -static -o "$d/winhost.exe" test/winhost.cpp -lgdi32 || exit 1
n=${1:-Complex}
cp "bin/$n.vst3/Contents/x86_64-win/$n.vst3" "$d/plugin.dll"
cd "$d" && env -i PATH=/usr/bin:/bin HOME="$HOME" WINEPREFIX="${WINEPREFIX:-/tmp/wp2}" WINEDEBUG=-all DISPLAY="${DISPLAY:-:99}" \
    LIBGL_ALWAYS_SOFTWARE=1 timeout 60 wine winhost.exe plugin.dll 3 > log.txt 2>&1
grep -a "asked for" log.txt | sort -u
grep -a "old song\|sound name" log.txt
grep -q "old song kept" log.txt || { echo "OLD SONGS CHANGE"; exit 1; }
grep -q "sound name kept" log.txt || { echo "THE NAME IS LOST"; exit 1; }
[ "$(grep -c closed log.txt)" = 2 ] && echo opens || { echo "DOES NOT OPEN"; tail -5 log.txt; exit 1; }
