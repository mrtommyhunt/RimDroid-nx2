#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
src=/tmp/waylith-libounce-source
git clone --depth 1 --branch 20261127 https://github.com/ouncebrew/libounce.git "$src"
test "$(git -C "$src" rev-parse HEAD)" = 00c83479fa023404d71736eaa9afe95fbfc303e8
test "$(git -C "$src" rev-parse 'HEAD^{tree}')" = 9b57af9dcbfcb2c2b80b17bf0fa6de41cd07eb57
cd "$src/nx"
cat "$here/offset_read.inc" >> source/runtime/devices/fs_dev.c
git diff --check
export PATH="$DEVKITPRO/devkitA64/bin:$PATH"
# Compile exactly one SDK translation unit using the pinned static Switch2 flags.
aarch64-none-elf-gcc -g -Wall -Werror -O2 -DNDEBUG=1 -ffunction-sections -fdata-sections \
  -mcpu=cortex-a78c+crypto -mtp=soft -fPIC -ftls-model=local-exec \
  -D__SWITCH__ -D__SWITCH2__ -DLIBNX_NO_DEPRECATION \
  -Iinclude -Iexternal/bsd/include -iquote include/switch \
  -c source/runtime/devices/fs_dev.c -o /tmp/fs_dev.o
# Replace only the original archive member, not the rest of the SDK.
for archive in libounce.a libounce_core.a; do
  lib="$DEVKITPRO/libounce/lib/$archive"
  test "$(aarch64-none-elf-ar t "$lib" | grep -cx fs_dev.o)" = 1
  aarch64-none-elf-ar rcs "$lib" /tmp/fs_dev.o
  aarch64-none-elf-nm --defined-only "$lib" | grep -E ' T rdFsdevPreadOwned$' > /tmp/waylith-offset-symbol.txt
done
git diff -- source/runtime/devices/fs_dev.c > "$here/driver-source.diff"
cp "$here/offset_read.inc" "$here/driver-offset-read.txt"
cp "$src/LICENSE.md" "$here/libounce-source-LICENSE.txt"
echo "Patched exact SDK FS driver; read-only offset entry present."
