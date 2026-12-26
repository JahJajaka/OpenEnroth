#!/bin/bash
# Usage: check-macos-libs.sh <app>
# Fails when the engine links a library from outside the system, such as XQuartz or Homebrew. Such a package does not start
# on a Mac without them. Paths that start with @ are left to the start check.
set -euo pipefail
bin="$1/Contents/MacOS/OpenEnroth"
fail() {
    echo "check-macos-libs: $*" >&2
    exit 1
}

if ! listing="$(otool -L "$bin" 2>&1)"; then
    fail "otool failed on $bin: $listing"
fi
libs="$(awk '/^\t/ { print $1 }' <<<"$listing")" # The library lines are tab-indented, the header is not.
[ -n "$libs" ] || fail "otool lists no library for $bin"
outside="$(grep -v -E '^(@|/System/|/usr/lib/)' <<<"$libs" || true)"
if [ -n "$outside" ]; then
    while IFS= read -r lib; do
        echo "check-macos-libs: $bin links $lib, outside /System/ and /usr/lib/" >&2
    done <<<"$outside"
    exit 1
fi
echo "check-macos-libs: OK"
