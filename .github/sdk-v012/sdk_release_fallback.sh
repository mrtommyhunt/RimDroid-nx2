#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Digests from official GitHub release assets at the versions used in v011 CI.
set -euxo pipefail
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
cd "$work"
fetch() {
  local repo="$1" tag="$2" name="$3" sha="$4"
  curl -fL --retry 3 "https://github.com/ouncebrew/$repo/releases/download/$tag/$name" -o "$name"
  echo "$sha  $name" | sha256sum -c -
  # The official pacman package contains opt/devkitpro plus PKGINFO metadata.
  tar --zstd -tf "$name" > "$name.list"
  # Reject absolute and traversal paths; only extract the SDK tree.
  ! grep -E '(^/|(^|/)\.\.(/|$))' "$name.list"
  grep -q '^opt/devkitpro/' "$name.list"
  tar --zstd -xf "$name" -C / --wildcards 'opt/devkitpro/*'
}
fetch libounce 20261127 libounce-20261127-1-any.pkg.tar.zst 5801b39badad7aa0444af3249dc43f84679c4ac61e9da9dcc9abffaad5b35d81
fetch ouncevk 20261123.1 ouncevk-20261123.1-1-any.pkg.tar.zst c2ee3f72e5d30e745eff5b82efdaeac1ffdcfd590a1cf63bac9ecc6f9507654a
fetch kaihen 20261201.1 libkaihen-20261201.1-1-any.pkg.tar.zst 6daf0e3d1930119f7e5d72a5de664e0fdee90d5267bc9feebcc47f8e41147552
test -f "$DEVKITPRO/libounce/switch2_rules"
"$DEVKITPRO/devkitA64/bin/aarch64-none-elf-gcc" --version
