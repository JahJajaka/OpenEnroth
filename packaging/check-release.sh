#!/bin/bash
# Usage: check-release.sh <tag>
# Checks that the public tag is at GITHUB_SHA, then downloads the four files of the release from their public addresses,
# without a token, and checks their sums.
# Needs GITHUB_REPOSITORY, GITHUB_SERVER_URL and GITHUB_SHA.
set -euo pipefail
tag="$1"
repo="$GITHUB_SERVER_URL/$GITHUB_REPOSITORY"
listed="$(git ls-remote "$repo" "refs/tags/$tag" "refs/tags/$tag^{}")"
tag_sha="$(awk -v tag="refs/tags/$tag" '$2 == (tag "^{}") { peeled = $1 } $2 == tag { direct = $1 } END { print (peeled != "" ? peeled : direct) }' <<<"$listed")"
[ "$tag_sha" = "$GITHUB_SHA" ] || { echo "check-release: the tag $tag is at $tag_sha, not at $GITHUB_SHA" >&2; exit 1; }
dir="$(mktemp -d)"
trap 'rm -rf "$dir"' EXIT
cd "$dir"
files=(OpenEnroth-MM8_nightly_Windows_x86_64.zip OpenEnroth-MM8_nightly_macOS_arm64.dmg OpenEnroth-MM8_nightly_Linux_x86_64.flatpak SHA256SUMS.txt)
for file in "${files[@]}"; do
    url="$repo/releases/download/$tag/$file"
    echo "downloading $url"
    curl --fail --silent --show-error --location --retry 5 --retry-all-errors --output "$file" "$url"
done
echo "release $tag, built commit $GITHUB_SHA"
for file in "${files[@]}"; do
    echo "$file size $(wc -c <"$file" | tr -d ' ') sha256 $(sha256sum "$file" | cut -d' ' -f1)"
done
[ "$(wc -l <SHA256SUMS.txt)" -eq 3 ] # `sha256sum -c` alone passes a list that leaves a package out.
sha256sum -c SHA256SUMS.txt
echo "check-release: OK"
