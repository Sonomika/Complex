#!/bin/sh
# On a Mac, after ./build.sh: makes Complex-mac.pkg, which puts the VST3, the CLAP and the app where they belong.
# It is not signed with a paid Apple account. To sign it one day: productsign --sign "Developer ID Installer: ..."
cd "$(dirname "$0")/.." || exit 1
version=$(sed -n 's/.*d_version(\([0-9]*\), *\([0-9]*\), *\([0-9]*\)).*/\1.\2.\3/p' plugin/Plugin.cpp)
[ -n "$version" ] || { echo "no version found in plugin/Plugin.cpp"; exit 1; }
work=build/pkg
rm -rf "$work" Complex-mac.pkg
root="$work/root"
mkdir -p "$root/Library/Audio/Plug-Ins/VST3" "$root/Library/Audio/Plug-Ins/CLAP" "$root/Applications" "$work/pages" \
    "$root/Library/Application Support/Sonomika/Complex"
cp -R bin/Complex.vst3 "$root/Library/Audio/Plug-Ins/VST3/" || exit 1
cp -R bin/Complex.clap "$root/Library/Audio/Plug-Ins/CLAP/" || exit 1
cp -R bin/Complex.app "$root/Applications/" || exit 1
cp bin/Licence.txt bin/Notices.txt "$root/Library/Application Support/Sonomika/Complex/" || exit 1
# without this the installer may "update" a copy it finds elsewhere on the disk instead of installing
pkgbuild --analyze --root "$root" "$work/parts.plist" || exit 1
i=0
while /usr/libexec/PlistBuddy -c "Print :$i" "$work/parts.plist" >/dev/null 2>&1; do
    /usr/libexec/PlistBuddy -c "Set :$i:BundleIsRelocatable false" "$work/parts.plist" 2>/dev/null ||
        /usr/libexec/PlistBuddy -c "Add :$i:BundleIsRelocatable bool false" "$work/parts.plist" || exit 1
    # an older version may be put back over a newer one
    /usr/libexec/PlistBuddy -c "Set :$i:BundleIsVersionChecked false" "$work/parts.plist" 2>/dev/null
    i=$((i + 1))
done
pkgbuild --root "$root" --component-plist "$work/parts.plist" --identifier app.sonomika.complex.pkg \
    --version "$version" --install-location / "$work/Complex.pkg" || exit 1
cp tools/licence.txt "$work/pages/License.txt"
cat >"$work/distribution.xml" <<END
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
    <title>Complex</title>
    <license file="License.txt"/>
    <options customize="never" require-scripts="false" hostArchitectures="x86_64,arm64"/>
    <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
    <volume-check><allowed-os-versions><os-version min="10.15"/></allowed-os-versions></volume-check>
    <choices-outline><line choice="all"/></choices-outline>
    <choice id="all" title="Complex"><pkg-ref id="app.sonomika.complex.pkg"/></choice>
    <pkg-ref id="app.sonomika.complex.pkg" version="$version">Complex.pkg</pkg-ref>
</installer-gui-script>
END
productbuild --distribution "$work/distribution.xml" --package-path "$work" --resources "$work/pages" \
    Complex-mac.pkg || exit 1
ls -l Complex-mac.pkg
