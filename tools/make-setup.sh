#!/bin/sh
# After ./build.sh windows, on Linux with nsis: makes Complex-setup.exe
cd "$(dirname "$0")/.." || exit 1
version=$(sed -n 's/.*d_version(\([0-9]*\), *\([0-9]*\), *\([0-9]*\)).*/\1.\2.\3/p' plugin/Plugin.cpp)
[ -n "$version" ] || { echo "no version found in plugin/Plugin.cpp"; exit 1; }
rm -f Complex-setup.exe
makensis -V2 -WX "-DVERSION=$version" tools/install-windows.nsi && ls -l Complex-setup.exe
