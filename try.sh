#!/bin/sh
# A quick build of the standalone for Linux, for looking at the panel. It rebuilds only what changed and prints every
# setting that the panel sends: bin-try/Complex
cd "$(dirname "$0")" || exit 1
dpf="$PWD/build/DPF-try"; mkdir -p build
[ -d "$dpf" ] || { cp -r ../DPF "$dpf" && rm -rf "$dpf/build" "$dpf/.git"; } || exit 1
make -C plugin -j2 jack DPF_PATH="$dpf" DPF_TARGET_DIR="$PWD/bin-try" DPF_BUILD_DIR="$PWD/build/try" CXXFLAGS="-DCOMPLEX_LINT"
