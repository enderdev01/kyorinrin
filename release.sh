#!/bin/bash
# Arma el .dmg para repartir: ./release.sh
# Va con firma temporal: macOS avisará la primera vez que se abra.
set -euo pipefail
cd "$(dirname "$0")"
./check.sh
app=$(./build.sh | tail -1)
name=$(basename "$app" .app)
version=$(awk -F'"' '/version: /{print $2; exit}' package.blood)
dmg="$name-$version-macos-arm64.dmg"
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
ditto "$app" "$stage/$name.app"
codesign --verify --strict "$stage/$name.app"
ln -s /Applications "$stage/Aplicaciones"
hdiutil create -quiet -ov -fs HFS+ -format UDZO -volname "$name" -srcfolder "$stage" "build/$dmg"
(cd build && shasum -a 256 "$dmg" | tee "$dmg.sha256")
