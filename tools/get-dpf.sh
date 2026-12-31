#!/bin/sh
# Gets DPF, the framework, in the version this was made with, puts our changes in, and leaves it beside this folder.
cd "$(dirname "$0")/.." || exit 1
[ -d ../DPF ] && echo "../DPF is there already" && exit 0
git clone https://github.com/DISTRHO/DPF ../DPF && cd ../DPF && git checkout -q 4238e1c7f0351bbe488d79f0899c540543ac7583 &&
    git submodule update --init --recursive && git apply "$OLDPWD/tools/dpf-changes.patch"
