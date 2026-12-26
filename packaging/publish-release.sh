#!/bin/bash
# Usage: publish-release.sh <tag> <dir with the three packages>
# Publishes the pre-release <tag> on the built commit. The first publish creates the release. A later publish replaces its
# files behind a notice, moves the tag and then sets the final notes.
# Needs GH_TOKEN with write access to contents, GITHUB_REPOSITORY, GITHUB_SERVER_URL and GITHUB_SHA.
set -euo pipefail
tag="$1"
cd "$2"
repo="$GITHUB_SERVER_URL/$GITHUB_REPOSITORY"
api="repos/$GITHUB_REPOSITORY"
packages=(OpenEnroth-MM8_nightly_Windows_x86_64.zip OpenEnroth-MM8_nightly_macOS_arm64.dmg OpenEnroth-MM8_nightly_Linux_x86_64.flatpak)

refs="$(gh api "$api/git/matching-refs/tags/$tag" --jq '.[].ref')" # Matches by prefix.
if grep -q -x -F "refs/tags/$tag" <<<"$refs"; then tag_exists=yes; else tag_exists=no; fi
release="$(gh api "$api/releases?per_page=100" --jq ".[] | select(.draft == false and .tag_name == \"$tag\") | .tag_name")"
sha256sum "${packages[@]}" >SHA256SUMS.txt
notes="$(mktemp)"
notice="$(mktemp)"
trap 'rm -f "$notes" "$notice"' EXIT
cat >"$notes" <<NOTES
Published $(date -u +%Y-%m-%d) (UTC) from commit [$GITHUB_SHA]($repo/commit/$GITHUB_SHA).

* Licence: LGPL-3.0.
* No game data is included. You need your own copy of Might and Magic VIII.
* The builds are unsigned.
* [Install steps]($repo/blob/$GITHUB_SHA/README.md#might-and-magic-viii-this-fork)
* To play Might and Magic VII, use [upstream OpenEnroth](https://github.com/OpenEnroth/OpenEnroth).
* These are nightly builds and may have bugs.
* Report bugs in MM8 at [the issues page]($repo/issues).
NOTES
cat >"$notice" <<'NOTICE'
The files of this nightly release are being replaced. They may come from two different commits, so do not download them until this notice is gone.
NOTICE

# Moves the tag to GITHUB_SHA, or creates it when missing.
set_tag() {
    if [ "$tag_exists" = yes ]; then
        gh api -X PATCH "$api/git/refs/tags/$tag" -f sha="$GITHUB_SHA" -F force=true >/dev/null
    else
        gh api -X POST "$api/git/refs" -f ref="refs/tags/$tag" -f sha="$GITHUB_SHA" >/dev/null
    fi
}

if [ -z "$release" ]; then
    set_tag
    gh release create "$tag" --repo "$GITHUB_REPOSITORY" --title "$tag" --notes-file "$notes" --prerelease \
        "${packages[@]}" SHA256SUMS.txt
else
    gh release edit "$tag" --repo "$GITHUB_REPOSITORY" --notes-file "$notice"
    gh release upload "$tag" --repo "$GITHUB_REPOSITORY" --clobber "${packages[@]}" SHA256SUMS.txt
    set_tag
    gh release edit "$tag" --repo "$GITHUB_REPOSITORY" --title "$tag" --notes-file "$notes" --prerelease
fi
