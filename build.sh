#!/bin/bash
# Compila y arma la app: ./build.sh
set -euo pipefail
cd "$(dirname "$0")"
name=$(awk -F'"' '/^pub const NAME/{print $2}' state.blood)
id=$(awk -F'"' '/^pub const APP_ID/{print $2}' state.blood)
app="build/$name.app"
version=$(awk -F'"' '/version: /{print $2; exit}' package.blood)
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
blood build kyorinrin.main -o "$app/Contents/MacOS/$name" --release
cp Kyorinrin.icns "$app/Contents/Resources/"
cat > "$app/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
    <key>CFBundleIdentifier</key><string>$id</string>
    <key>CFBundleName</key><string>$name</string>
    <key>CFBundleExecutable</key><string>$name</string>
    <key>CFBundleIconFile</key><string>Kyorinrin</string>
    <key>CFBundlePackageType</key><string>APPL</string>
    <key>CFBundleShortVersionString</key><string>$version</string>
    <key>CFBundleVersion</key><string>$version</string>
    <key>CFBundleDevelopmentRegion</key><string>es</string>
    <key>NSHighResolutionCapable</key><true/>
    <key>CFBundleDocumentTypes</key>
    <array><dict>
        <key>CFBundleTypeName</key><string>Documento Markdown</string>
        <key>CFBundleTypeRole</key><string>Editor</string>
        <key>LSHandlerRank</key><string>Alternate</string>
        <key>LSItemContentTypes</key><array><string>net.daringfireball.markdown</string></array>
        <key>CFBundleTypeExtensions</key><array><string>md</string><string>markdown</string><string>mdown</string><string>mkd</string><string>mdx</string></array>
    </dict></array>
    <key>UTImportedTypeDeclarations</key>
    <array><dict>
        <key>UTTypeIdentifier</key><string>net.daringfireball.markdown</string>
        <key>UTTypeConformsTo</key><array><string>public.plain-text</string></array>
        <key>UTTypeTagSpecification</key><dict><key>public.filename-extension</key><array><string>md</string><string>markdown</string><string>mdown</string><string>mkd</string><string>mdx</string></array></dict>
    </dict></array>
</dict>
</plist>
PLIST
# La app solo acepta actualizaciones con esta firma: la huella es la de `renew.blood`.
# Sin ese certificado va con firma temporal: funciona, pero no sirve para repartir.
seal=$(awk -F'H\\\\"' '/certificate leaf = H/{print substr($2, 1, 40); exit}' renew.blood)
signer=$(security find-identity -p codesigning | awk -v seal="$seal" '$2 == seal {print $2; exit}')
codesign --force --sign "${signer:--}" "$app"
echo "$PWD/$app"
