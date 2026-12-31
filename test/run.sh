#!/bin/sh
# Builds and runs the checks that must pass before a release. Usage: test/run.sh [name ...]
cd "$(dirname "$0")/.." || exit 1
tests=${*:-"safety functional presetio folder packs feet steps_pitch steplock monoglide steps quant lights matrix2 vdtypes tape bent echo grains fxorder keytrack drypresets retrigger distortion motion morphfx drivelevel voiceopts lfokey noiselevel filters morphsmooth modshape splitsteps modsync driveplaces once keys adsr bass randomlevel pedal stayclose polyglide tags filterkey volenv tight amount twosteps oscpan corrupt morematrix scales levelsteps fxfilter"}
out=$(mktemp -d); failed=0
for t in $tests; do
    if ! g++ -O2 -std=c++17 -pthread -Iplugin "test/$t.cpp" -o "$out/$t" 2> "$out/$t.log"; then
        echo "FAIL  $t (does not build)"; grep -m3 error "$out/$t.log"; failed=1; continue
    fi
    if "$out/$t" > "$out/$t.txt" 2>&1; then echo "ok    $t"; else echo "FAIL  $t"; tail -3 "$out/$t.txt"; failed=1; fi
done
rm -rf "$out"
[ $failed = 0 ] && echo "ALL PASS" || echo "SOMETHING FAILED"
exit $failed
