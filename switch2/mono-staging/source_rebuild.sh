#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
runtime="$root/.runtime"
sdk="$root/.mono-sdk"
# Full native runtime source build attempt. Prebuilt SDK ICU is only a dependency.
# No old allocator object is used by the rebuilt archive.
cp "$root/allocator.c" "$runtime/src/mono/mono/utils/mono-codeman-libnx.c"
python3 - "$runtime" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1])/"src/mono/mono"
h=p/"utils/mono-codeman.h"
s=h.read_text()
old="guint8* mono_codeman_disable_write_ex (void* write_address, const char* trace_line);"
assert s.count(old)==1
h.write_text(s.replace(old,old+"\n#if HOST_LIBNX\nguint8* mono_codeman_disable_write_range_ex (void* write_address, int size, const char* trace_line);\n#endif"))
cmake=p/"utils/CMakeLists.txt"
s=cmake.read_text()
s += '\nif(HOST_LIBNX)\n    target_include_directories(utils_objects PRIVATE "$ENV{DEVKITPRO}/portlibs/switch2/include" "$ENV{DEVKITPRO}/libounce/include")\nendif()\n'
cmake.write_text(s)
c=p/"utils/mono-codeman.c"
s=c.read_text()
s += """
#if HOST_LIBNX
extern int rd_nx_jit_publish_new (void*, size_t);
guint8* mono_codeman_disable_write_range_ex (void* address, int size, const char* trace_line)
{
    if (mono_aot_mode == MONO_AOT_MODE_FULL)
        return (guint8*)address;
    // Do not allow unknown size or already published live code.
    if (size <= 0 || rd_nx_jit_publish_new(address, (size_t)size) != 0)
        g_error("RimDroid: refused unsafe or failed Mono publication");
    guint8* rx=mono_codeman_find_exec_address(address,trace_line);
    g_assert(rx != NULL);
    return rx;
}
#endif
"""
c.write_text(s)
m=p/"mini/mini-runtime.h"
s=m.read_text()
old="buf = mono_codeman_disable_write_ex (buf, G_STRLOC);"
assert s.count(old)==1
# Define platform dispatch outside macro to preserve valid preprocessor syntax.
anchor="#define MINI_END_CODEGEN_EX(buf,size,type,arg)"
assert s.count(anchor)==1
s=s.replace(anchor,"#if HOST_LIBNX\n#define RD_END_WRITE(buf,size) mono_codeman_disable_write_range_ex ((buf),(size),G_STRLOC)\n#else\n#define RD_END_WRITE(buf,size) mono_codeman_disable_write_ex ((buf),G_STRLOC)\n#endif\n"+anchor).replace(old,"buf = RD_END_WRITE(buf,__size);")
m.write_text(s)
m=p/"mini/mini.c"
s=m.read_text()
old="cfg->native_code = mono_codeman_disable_write_ex (cfg->native_code, G_STRLOC);"
assert s.count(old)==1
s=s.replace(old,"#if HOST_LIBNX\n\tcfg->native_code = mono_codeman_disable_write_range_ex (cfg->native_code, cfg->code_len, G_STRLOC);\n#else\n\t"+old+"\n#endif")
m.write_text(s)
PY
export ROOTFS_DIR="$DEVKITPRO"
export ICU_NX_INSTALL_DIR="$sdk/icu/libnx"
export CFLAGS="-I$DEVKITPRO/portlibs/switch2/include -I$DEVKITPRO/libounce/include"
export CXXFLAGS="$CFLAGS"
cd "$runtime"
./build.sh --subset mono.runtime --cross -a arm64 --os libnx -c Debug
library=artifacts/obj/mono/libnx.arm64.Debug/out/lib/libmonosgen-2.0.a
test -s "$library"
"$DEVKITPRO/devkitA64/bin/aarch64-none-elf-nm" --defined-only "$library" > "$root/full-runtime-symbols.txt"
grep -E ' T rd_nx_staging_abi$' "$root/full-runtime-symbols.txt"
grep -E ' T mono_codeman_disable_write_range_ex$' "$root/full-runtime-symbols.txt"
mkdir -p "$root/full-runtime"
cp "$library" "$root/full-runtime/"
cp LICENSE.TXT THIRD-PARTY-NOTICES.TXT "$root/full-runtime/"
