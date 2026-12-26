#!/bin/bash
# Main executable of "OpenEnroth MM8.app". Its own data and user folders keep it apart from an OpenEnroth MM7 install.
set -eu
here="$(cd "$(dirname "$0")" && pwd)"
data="$HOME/Library/Application Support/OpenEnroth MM8"
user="$HOME/.openenroth-mm8"
mkdir -p "$data" "$user" # The engine refuses a path that does not exist.
exec "$here/OpenEnroth" --data-path "$data" --user-path "$user" "$@"
