#!/bin/bash
# Usage: package-macos.sh <built source dir> <output dmg>
# Turns the built OpenEnroth.app into "OpenEnroth MM8.app", with its own name, identifier and launcher.
set -euo pipefail
src="$(cd "$1" && pwd)"
out="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"
here="$(cd "$(dirname "$0")" && pwd)"
stage="$(mktemp -d)"
app="$stage/OpenEnroth MM8.app"
ditto "$src/build/src/Bin/OpenEnroth/OpenEnroth.app" "$app"
cp "$here/launcher.sh" "$app/Contents/MacOS/openenroth-mm8-launcher"
chmod +x "$app/Contents/MacOS/openenroth-mm8-launcher"
cp "$src/LICENSE" "$src/NOTICE" "$app/Contents/Resources/"
plist="$app/Contents/Info.plist"
plutil -replace CFBundleExecutable -string openenroth-mm8-launcher "$plist"
plutil -replace CFBundleName -string "OpenEnroth MM8" "$plist"
plutil -replace CFBundleDisplayName -string "OpenEnroth MM8" "$plist"
plutil -replace CFBundleIdentifier -string io.github.jahjajaka.openenroth-mm8 "$plist"
plutil -replace LSArchitecturePriority -json '["arm64"]' "$plist" # Without it a script executable counts as Intel.
# The edits above break the signature of the link step. Nested code is signed first, then the bundle.
codesign --force --sign - "$app/Contents/MacOS/OpenEnroth"
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
"$src/distribution/macos/make_dmg.sh" "$app" "$app/Contents/Resources/OpenEnroth.icns" \
    "$src/distribution/macos/background.jpg" "$out"
