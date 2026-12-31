#!/bin/sh
# tools/notices.sh folder: puts the licence page and all the licences that have to travel with Complex into that folder
cd "$(dirname "$0")/.." || exit 1
line="=============================================================================="
cp tools/licence.txt "$1/Licence.txt" || exit 1
{
    cat THIRD-PARTY.txt
    printf '\n%s\nIBM Plex Mono\n%s\n\n' $line $line && cat plugin/fonts/OFL-IBMPlex.txt
    printf '\n%s\nLucide\n%s\n\n' $line $line && cat plugin/ui/icons-LICENSE.txt
    printf '\n%s\nComplex\n%s\n\n' $line $line && cat LICENSE
} >"$1/Notices.txt"
