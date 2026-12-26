#!/bin/bash
# Usage: start-check.sh <log dir> <data dir> <user dir> <command...>
# Starts an unpacked package twice from the current directory: with --help, then with --headless and no game data.
# The second start must fail on the missing data and its log must name the given data and user paths.
set -euo pipefail
logs="$1" data="$2" user="$3"
shift 3
mkdir -p "$logs"
fail() {
    echo "start-check: $*" >&2
    exit 1
}

rc=0
"$@" --help </dev/null >"$logs/help.log" 2>&1 || rc=$?
cat "$logs/help.log"
[ "$rc" -eq 1 ] || fail "--help exited $rc, want 1" # The engine's own exit code for help.
grep -F -q "Print help and exit." "$logs/help.log" || fail "--help did not print the help text" # A crash exits 1 too.

rc=0
"$@" --headless </dev/null >"$logs/headless.log" 2>&1 || rc=$? # Stdin is closed so the Windows key wait ends.
cat "$logs/headless.log"
[ "$rc" -ne 0 ] || fail "the start without game data exited 0"
grep -F -q "validation failed, missing" "$logs/headless.log" || fail "the start did not fail on missing game data"
tr '\\' / <"$logs/headless.log" >"$logs/headless.slash.log" # The engine logs Windows paths with backslashes.
names() { # The log line "Using <kind> path '<dir>'", with or without a trailing slash, in either slash style.
    local dir
    dir="$(printf '%s' "$2" | tr '\\' /)"
    grep -i -F -q -e "Using $1 path '$dir'" -e "Using $1 path '$dir/'" "$logs/headless.slash.log"
}
names data "$data" || fail "the log does not name the data path $data"
names user "$user" || fail "the log does not name the user path $user"
echo "start-check: OK"
