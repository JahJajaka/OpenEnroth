#!/bin/bash
# Command of the Flatpak. Its own data and user folders keep it apart from an OpenEnroth MM7 install.
set -eu
user="${XDG_DATA_HOME:-$HOME/.local/share}/mm8"
data="$user/data"
mkdir -p "$data" # The engine refuses a path that does not exist.
if ! find -L "$data" -mindepth 2 -maxdepth 2 -ipath '*/anims/magicdod.vid' | grep -q .; then
    message="Might and Magic VIII game data not found.

Copy these folders of your Might and Magic VIII install into $data:
  Anims (magicdod.vid, mightdod.vid)
  Data (bitmaps.lod, games.lod, icons.lod, sprites.lod)
Copy the other game folders, such as Music, there too."
    echo "$message" >&2
    if [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then # zenity needs a display.
        zenity --error --no-markup --text "$message" || true
    fi
    exit 1
fi
exec OpenEnroth --data-path "$data" --user-path "$user" "$@"
