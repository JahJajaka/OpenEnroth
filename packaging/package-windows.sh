#!/bin/bash
# Usage: package-windows.sh <built source dir> <output zip>
# Adds the licence files and the portable marker to what the OpenEnroth_Package target made.
set -euo pipefail
src="$(cd "$1" && pwd)"
out="$(cd "$(dirname "$2")" && pwd)/$(basename "$2")"
stage="$(mktemp -d)"
cd "$stage"
cmake -E tar xf "$src/build/distribution/OpenEnroth.zip"
cp "$src/LICENSE" "$src/NOTICE" .
: > .portable # Keeps data, saves and settings in the folder the game is unzipped into.
shopt -s dotglob
cmake -E tar cf "$out" --format=zip -- *
