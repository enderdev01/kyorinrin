#!/bin/bash
# Arma en build/release-VERSIÓN lo que se reparte: ./release.sh [CARPETA_DE_WINDOWS]
# Mac: el .dmg para instalar y el .zip con el que la app se actualiza sola.
# Windows: con la carpeta que deja la acción de GitHub (.exe y .zip), firma el .exe para que la app instalada lo acepte.
set -euo pipefail
cd "$(dirname "$0")"
./check.sh
app=$(./build.sh | tail -1)
name=$(basename "$app" .app)
version=$(awk -F'"' '/version: /{print $2; exit}' package.blood)
seal=$(awk -F'H\\\\"' '/certificate leaf = H/{print substr($2, 1, 40); exit}' renew.blood)
# Con otra firma, las apps instaladas rechazarían la actualización.
codesign --verify --strict --deep -R="identifier \"$(plutil -extract CFBundleIdentifier raw "$app/Contents/Info.plist")\" and certificate leaf = H\"$seal\"" "$app"
out="$PWD/build/release-$version"
stage=$(mktemp -d)
trap 'rm -rf "$stage"' EXIT
mkdir -p "$out"
ditto "$app" "$stage/$name.app"
ln -s /Applications "$stage/Aplicaciones"
hdiutil create -quiet -ov -fs HFS+ -format UDZO -volname "$name" -srcfolder "$stage" "$out/$name-$version-macos-arm64.dmg"
rm -f "$out/$name-$version-macos-arm64.zip"
ditto -c -k --keepParent "$app" "$out/$name-$version-macos-arm64.zip"
if [ $# -gt 0 ]; then
    exe="$name-$version-windows-x64.exe"
    cp "$1/$exe" "$1/$name-$version-windows-x64.zip" "$out/"
    # La clave no toca el disco: va del llavero a openssl. Lo firmado es lo que comprueba `kyorinrin_win_genuine`.
    printf 'kyorinrin %s %s\n' "$version" "$(shasum -a 256 "$out/$exe" | cut -d' ' -f1)" > "$stage/texto"
    /usr/bin/openssl dgst -sha256 -sign <(security find-generic-password -s "Kyorinrin clave de Windows" -w | /usr/bin/openssl base64 -d -A) -out "$out/$exe.firma" "$stage/texto"
    awk '/release_key\[384\]/{on=1; next} /^};/{on=0} on' win.c | grep -o '0x[0-9A-F][0-9A-F]' | cut -c3- | tr -d '\n' > "$stage/publica"
    [ "$(/usr/bin/openssl rsa -noout -modulus -in <(security find-generic-password -s "Kyorinrin clave de Windows" -w | /usr/bin/openssl base64 -d -A) | cut -d= -f2)" = "$(cat "$stage/publica")" ] || { echo "La clave del llavero no es la de win.c" >&2; exit 1; }
fi
cd "$out"
# Solo para verlas aquí: GitHub ya guarda la huella de cada archivo.
shasum -a 256 "$name-$version"-*
