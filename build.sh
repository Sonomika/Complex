#!/bin/sh
# Builds the VST3, the CLAP and the standalone into bin/: for the system it runs on (Linux or macOS), or with "windows"
# for Windows, from Linux. DPF has to be beside this folder (tools/get-dpf.sh). Always from scratch: a partial rebuild
# once mixed old and new parts, and the window came up blank.
cd "$(dirname "$0")" || exit 1
system=${1:-$(uname)}
[ -d ../DPF ] || { echo "DPF is missing: run tools/get-dpf.sh"; exit 1; }
dpf="$PWD/build/DPF-$system" # each system its own copy, because it keeps what it has built
mkdir -p build bin
[ -d "$dpf" ] || { cp -r ../DPF "$dpf" && rm -rf "$dpf/build" "$dpf/.git"; } || exit 1
rm -rf build/Complex bin/Complex bin/Complex.*
set -- DPF_PATH="$dpf" DPF_TARGET_DIR="$PWD/bin" DPF_BUILD_DIR="$PWD/build/Complex"
if [ "$system" = windows ]; then
    set -- "$@" WINDOWS=true CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar
elif [ "$system" = Darwin ]; then # one file for Intel and Apple Silicon
    a="-arch x86_64 -arch arm64 -mmacosx-version-min=10.15"
    CFLAGS="$a"; CXXFLAGS="$a"; LDFLAGS="$a"; export CFLAGS CXXFLAGS LDFLAGS
fi
make -C plugin -j"$(getconf _NPROCESSORS_ONLN)" "$@" || exit 1
if [ "$system" = Darwin ]; then # Apple Silicon only starts what is signed; this is the free kind, without an account
    for f in bin/Complex.*; do codesign --force --deep -s - "$f"; done
fi
./tools/notices.sh bin || exit 1
ls bin
