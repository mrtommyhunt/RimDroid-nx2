#!/usr/bin/env bash
set -euxo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
sdk="$root/.mono-sdk"; nx="$root/.mono-nx"; runtime="$root/.runtime"
mono="$sdk/dotnet_runtime/artifacts/obj/mono/libnx.arm64.Debug/out/lib/libmonosgen-2.0.a"
headers="$sdk/dotnet_runtime/artifacts/bin/mono/libnx.arm64.Debug/include/mono-2.0"
source_header="$runtime/src/mono/mono/utils/mono-codeman-libnx.h"
test -f "$mono";test -f "$source_header"
export PATH="$DEVKITPRO/devkitA64/bin:$PATH"
mkdir -p "$root/.objects"
# Preserve exact original archive member identity, and verify public symbol replacement.
aarch64-none-elf-ar t "$mono" > "$root/.objects/archive-members.txt"
aarch64-none-elf-nm -A --defined-only "$mono" > "$root/.objects/archive-before.symbols"
member="$(awk -F: '/ [Tt] nx_jit_new$/ {print $(NF-1)}' "$root/.objects/archive-before.symbols")"
printf 'Allocator member by symbol: %s\n' "$member"
test -n "$member"
test "$(printf '%s\n' "$member" | wc -l)" = 1
case "$member" in */*|*..*) echo "Unexpected archive member path"; exit 1;; esac
grep -Fx "$member" "$root/.objects/archive-members.txt"
test "$(grep -Fxc "$member" "$root/.objects/archive-members.txt")" = 1
aarch64-none-elf-ar p "$mono" "$member" > "$root/.objects/original.o"
aarch64-none-elf-gcc -c -O2 -g -Wall -Wextra -Werror -mcpu=cortex-a78c+crypto -mtp=soft -fPIE -D__SWITCH__ \
  -I"$headers" -I"$(dirname "$source_header")" -I"$DEVKITPRO/libounce/include" -I"$DEVKITPRO/portlibs/switch2/include" \
  "$root/allocator.c" -o "$root/.objects/$member"
aarch64-none-elf-nm --defined-only --extern-only "$root/.objects/original.o" | awk '{print $NF}' | sort > "$root/.objects/original.symbols"
aarch64-none-elf-nm --defined-only --extern-only "$root/.objects/$member" | awk '{print $NF}' | sort > "$root/.objects/replacement.symbols"
test -z "$(comm -23 "$root/.objects/original.symbols" "$root/.objects/replacement.symbols")"
aarch64-none-elf-ar rcs "$mono" "$root/.objects/$member"
aarch64-none-elf-nm --defined-only "$mono" | grep ' T rd_nx_staging_abi$' > "$root/.objects/archive-marker.txt"
cat "$root/.objects/archive-marker.txt"
# Use proven v0.0.4 SDK layout/link recipe, but a new NRO and source allocator.
python3 - "$nx/native/interpreter/Makefile" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1]);s=p.read_text()
s=s.replace('$(DEVKITPRO)/libnx/switch_rules','$(DEVKITPRO)/libounce/switch2_rules').replace('$(DEVKITPRO)/libnx/switch.specs','$(DEVKITPRO)/libounce/switch.specs').replace('-march=armv8-a+crc+crypto -mtune=cortex-a57','$(SWITCH2_CPU)').replace('-lnx -lm -lstdc++','-lkaihen -lnx -lm -lstdc++')
# Header from the pinned runtime source; added to compiler include path.
s=s.replace('-Wl,-Map,$(notdir $*.map)','-Wl,-Map,$(notdir $*.map) -Wl,-u,mono_jit_init,-u,mono_runtime_invoke')
s=s.replace('-DU_DISABLE_RENAMING=1','-DU_DISABLE_RENAMING=1 -I$(RD_MONO_HEADER)')
p.write_text(s)
PY
cp "$root/main.c" "$nx/native/interpreter/source/main.c"
export MONO_NX_ROOT="$sdk/dotnet_runtime" ICU_NX_INSTALL_DIR="$sdk/icu/libnx" RD_MONO_HEADER="$(dirname "$source_header")"
make -C "$nx/native/interpreter" MONO_NX_USE_CIMGUI=0 MONO_NX_USE_SDL2=0 MONO_NX_USE_OPENGL=0 MONO_NX_USE_OPENAL=0 TARGET=rimdroid-nx2-mono-v005 NO_ICON=1 APP_TITLE="RimDroid NX2 Mono Staging" APP_VERSION=0.0.5
elf="$nx/native/interpreter/rimdroid-nx2-mono-v005.elf"
aarch64-none-elf-nm --defined-only "$elf" > "$root/.objects/final.symbols"
for symbol in rd_nx_staging_abi rd_nx_jit_publish_new nx_jit_new mono_get_runtime_build_info mono_jit_init mono_runtime_invoke; do
  grep -E " [Tt] $symbol$" "$root/.objects/final.symbols"
done
