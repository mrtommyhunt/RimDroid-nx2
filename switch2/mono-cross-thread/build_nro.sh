#!/usr/bin/env bash
set -euxo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
sdk="$root/.mono-sdk"; nx="$root/.mono-nx"; runtime="$root/.runtime"
export PATH="$DEVKITPRO/devkitA64/bin:$PATH"
# Use the rebuilt mono library AND component libraries from the same compile.
original="$sdk/dotnet_runtime/artifacts/obj/mono/libnx.arm64.Debug/out/lib"
rebuilt="$runtime/artifacts/obj/mono/libnx.arm64.Debug/out/lib"
for f in libmonosgen-2.0.a libmono-component-debugger-static.a libmono-component-diagnostics_tracing-stub-static.a libmono-component-hot_reload-stub-static.a libmono-component-marshal-ilgen-static.a; do
  test -s "$rebuilt/$f"
  cp "$rebuilt/$f" "$original/$f"
  cmp "$rebuilt/$f" "$original/$f"
done
sha256sum "$rebuilt/libmonosgen-2.0.a" > "$root/native-archive.sha256"
python3 - "$nx/native/interpreter/Makefile" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1]);s=p.read_text()
s=s.replace('$(DEVKITPRO)/libnx/switch_rules','$(DEVKITPRO)/libounce/switch2_rules').replace('$(DEVKITPRO)/libnx/switch.specs','$(DEVKITPRO)/libounce/switch.specs').replace('-march=armv8-a+crc+crypto -mtune=cortex-a57','$(SWITCH2_CPU)').replace('-lnx -lm -lstdc++','-lkaihen -lnx -lm -lstdc++')
s=s.replace('-DU_DISABLE_RENAMING=1','-DU_DISABLE_RENAMING=1 -I$(RD_MONO_HEADER)')
p.write_text(s)
PY
cp "$root/main.c" "$nx/native/interpreter/source/main.c"
export MONO_NX_ROOT="$sdk/dotnet_runtime" ICU_NX_INSTALL_DIR="$sdk/icu/libnx" RD_MONO_HEADER="$runtime/src/mono/mono/utils"
make -C "$nx/native/interpreter" MONO_NX_USE_CIMGUI=0 MONO_NX_USE_SDL2=0 MONO_NX_USE_OPENGL=0 MONO_NX_USE_OPENAL=0 TARGET=rimdroid-nx2-mono-v007 NO_ICON=1 APP_TITLE="RimDroid NX2 Cross-thread" APP_VERSION=0.0.7
elf="$nx/native/interpreter/rimdroid-nx2-mono-v007.elf"
aarch64-none-elf-nm --defined-only "$elf" > "$root/final.symbols"
for symbol in rd_nx_staging_abi rd_nx_managed_ready rd_nx_jit_reader_acquire rd_nx_jit_reader_release rd_nx_jit_try_free rd_nx_jit_publish_new mono_codeman_disable_write_range_ex mono_jit_init mono_runtime_invoke; do
  grep -E " [Tt] $symbol$" "$root/final.symbols"
done
