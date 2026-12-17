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
s=s.replace('LIBS\t:=','LIBS\t:= $(RD_AOT_OBJECTS) ',1)
assert '$(RD_AOT_OBJECTS)' in s
p.write_text(s)
PY
cp "$root/main.c" "$nx/native/interpreter/source/main.c"
cp "$root/aot-evidence/registration.h" "$nx/native/interpreter/source/rd_aot_modules.h"
python3 - "$nx/native/shared/dl_shim.c" <<'PYSHIM'
import pathlib,sys
p=pathlib.Path(sys.argv[1]);s=p.read_text()
a='void* getsym_Internal(const char *name)\n{'
assert s.count(a)==1
p.write_text(s.replace(a,'extern int rd_nx_probe_native_add(int,int);\nextern void rd_nx_thread_trace(int);\n'+a+'\n    if (strcmp(name,"rd_nx_probe_native_add")==0) return (void*)rd_nx_probe_native_add;\n    if (strcmp(name,"rd_nx_thread_trace")==0) return (void*)rd_nx_thread_trace;'))
PYSHIM
export RD_AOT_OBJECTS="$root/aot-output/System.Private.CoreLib.dll.o $root/aot-output/System.Runtime.dll.o $root/aot-output/System.Threading.dll.o $root/aot-output/System.Threading.Thread.dll.o $root/aot-output/Probe.dll.o $root/aot-output/Stress.dll.o"
export MONO_NX_ROOT="$sdk/dotnet_runtime" ICU_NX_INSTALL_DIR="$sdk/icu/libnx" RD_MONO_HEADER="$runtime/src/mono/mono/utils"
make -C "$nx/native/interpreter" MONO_NX_USE_CIMGUI=0 MONO_NX_USE_SDL2=0 MONO_NX_USE_OPENGL=0 MONO_NX_USE_OPENAL=0 TARGET=rimdroid-nx2-mono-v012 NO_ICON=1 APP_TITLE="RimDroid NX2 Checked Probe" APP_VERSION=0.0.12
elf="$nx/native/interpreter/rimdroid-nx2-mono-v012.elf"
aarch64-none-elf-nm --defined-only "$elf" > "$root/final.symbols"
for symbol in rd_nx_staging_abi rd_nx_static_only rd_nx_probe_method rd_nx_stress_method rd_nx_probe_native_add rd_nx_thread_trace rd_nx_gc_barrier_register rd_nx_gc_barrier_protect rd_nx_probe_cache_begin rd_nx_probe_cache_end rd_nx_block rd_nx_stage rd_nx_managed_ready mono_aot_register_module rd_nx_jit_publish_new mono_codeman_disable_write_range_ex mono_jit_init mono_runtime_invoke; do
  grep -E " [Tt] $symbol$" "$root/final.symbols"
done
aarch64-none-elf-readelf -lW "$elf" > "$root/aot-evidence/final-program-headers.txt"
aarch64-none-elf-readelf -rW "$elf" > "$root/aot-evidence/final-relocations.txt"
aarch64-none-elf-readelf -dW "$elf" > "$root/aot-evidence/final-dynamic.txt"
if grep -q TEXTREL "$root/aot-evidence/final-dynamic.txt"; then echo 'Unexpected dynamic text relocations'; exit 1; fi
for sym in $(sed -n 's/^RD_REGISTER(\([A-Za-z0-9_]*\),.*$/\1/p' "$root/aot-evidence/registration.h"); do
    grep -E " $sym$" "$root/final.symbols"
done
for sym in interp_to_native_trampoline native_to_interp_trampoline; do
    grep -E " $sym$" "$root/final.symbols"
done

python3 "$root/audit_aot.py" "$root/aot-evidence" | tee "$root/aot-evidence/final-relocation-audit.txt"
