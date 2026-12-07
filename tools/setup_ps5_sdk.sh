#!/usr/bin/env bash
# Install a pinned public SDK in a user-selected, previously absent directory.
set -euo pipefail
dest="${1:?Usage: bash tools/setup_ps5_sdk.sh NEW_DIRECTORY}"
if [[ -e "$dest" ]]; then echo "Destination already exists" >&2; exit 2; fi
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
curl --fail --location --retry 3 --proto '=https' \
  https://github.com/ps5-payload-dev/sdk/releases/download/v0.50/ps5-payload-sdk.zip \
  -o "$tmp/sdk.zip"
echo "2993a69e52fea04a32bf1753318fc60b3f918ab635bdf946870e7d1849557bb2  $tmp/sdk.zip" | sha256sum -c -
unzip -q "$tmp/sdk.zip" -d "$tmp/unpacked"
root="$tmp/unpacked/ps5-payload-sdk"
test -f "$root/toolchain/prospero.mk"
mkdir -p "$(dirname "$dest")"
mv "$root" "$dest"
printf 'SDK installed at %s\n' "$dest"
