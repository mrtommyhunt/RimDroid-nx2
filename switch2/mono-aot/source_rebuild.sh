#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
runtime="$root/.runtime"
sdk="$root/.mono-sdk"
# Full native runtime source build attempt. Prebuilt SDK ICU is only a dependency.
# No old allocator object is used by the rebuilt archive.
cp "$root/allocator.c" "$runtime/src/mono/mono/utils/mono-codeman-libnx.c"
cp "$root/aot-evidence/rd_probe_identity.h" "$root/aot-evidence/rd_stress_identity.h" "$runtime/src/mono/mono/metadata/"
cat "$root/probe_runtime.inc" >> "$runtime/src/mono/mono/metadata/class.c"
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
# Fail before known live writes; these are not implemented staging operations.
def guard(file, signature, code):
    f=p/file
    t=f.read_text()
    anchor=signature+"\n{"
    assert t.count(anchor)==1 or (signature.startswith("guint8* mono_codeman_find_write_address") and t.count(anchor)==2), signature
    f.write_text(t.replace(anchor, anchor+"\n#if HOST_LIBNX\n\t"+code+"\n#endif",1))
guard("mini/tramp-arm64.c","mono_arch_patch_callsite (guint8 *method_start, guint8 *code_ptr, guint8 *addr)",'rd_nx_block("BLOCKED: live callsite patch");')
guard("mini/tramp-arm64.c","mono_arch_patch_jump_trampoline (guint8 *jump_tramp, guint8 *addr)",'rd_nx_block("BLOCKED: live jump trampoline patch");')
guard("mini/tramp-arm64.c","mono_arch_patch_plt_entry (guint8 *code, gpointer *got, host_mgreg_t *regs, guint8 *addr)",'rd_nx_block("BLOCKED: unaudited PLT slot patch");')
guard("mini/mini-arm64.c","emit_thunk (guint8 *code, gconstpointer target)",'rd_nx_block("BLOCKED: unaudited thunk");')
guard("mini/mini-arm64.c","mono_arch_patch_code_new (MonoCompile *cfg, guint8 *code, MonoJumpInfo *ji, gpointer target)",'rd_nx_block("BLOCKED: ARM64 code patch");')
guard("mini/mini-arm64.c","mono_arch_set_breakpoint (MonoJitInfo *ji, guint8 *ip)",'rd_nx_block("BLOCKED: breakpoint patch");')
guard("mini/mini-arm64.c","mono_arch_clear_breakpoint (MonoJitInfo *ji, guint8 *ip)",'g_error("RimDroid: breakpoint clear blocked");')

# Exact pinned source anchors; fail the build if the source diverges.
decl = 'extern void rd_nx_stage (const char *);\nextern void rd_nx_block (const char *) __attribute__((noreturn));\n'
for file in ["utils/mono-codeman.c","utils/mono-mmap-libnx.c","mini/tramp-arm64.c","mini/mini-arm64.c","mini/mini-runtime.c","mini/aot-runtime.c","metadata/appdomain.c"]:
    f=p/file
    f.write_text(decl+f.read_text())
guard("utils/mono-codeman.c","mono_code_manager_reserve_align (MonoCodeManager *cman, int size, int alignment)",'if (!cman->no_exec) rd_nx_block("BLOCKED: executable code-manager reserve");')
guard("utils/mono-codeman.c","guint8* mono_codeman_enable_write_ex (void* address, const char* trace_line)",'rd_nx_block("BLOCKED: executable write-address request");')
guard("utils/mono-codeman.c","guint8* mono_codeman_find_write_address (void* exec_address, const char* trace_line)",'rd_nx_block("BLOCKED: executable write alias lookup");')
guard("utils/mono-mmap-libnx.c","mono_valloc (void *addr, size_t length, int flags, MonoMemAccountType type)",'if (flags & (MONO_MMAP_EXEC|MONO_MMAP_JIT)) rd_nx_block("BLOCKED: fake mmap executable allocation");')
# This function has a tab following its opening brace in the pinned source.
guard("utils/mono-mmap-libnx.c","mono_valloc_aligned (size_t size, size_t alignment, int flags, MonoMemAccountType type)",'if (flags & (MONO_MMAP_EXEC|MONO_MMAP_JIT)) rd_nx_block("BLOCKED: aligned fake mmap executable allocation");')
guard("utils/mono-mmap-libnx.c","mono_mprotect (void *addr, size_t length, int flags)",'if (flags & (MONO_MMAP_EXEC|MONO_MMAP_JIT)) rd_nx_block("BLOCKED: executable mprotect");\n\tif ((flags & (MONO_MMAP_WRITE|MONO_MMAP_DISCARD)) && ((uintptr_t)addr < (uintptr_t)heap_start || length > total_memory || (uintptr_t)addr-(uintptr_t)heap_start > total_memory-length)) rd_nx_block("BLOCKED: protection change outside fake heap");')
def stage(file, anchor, label, after=False):
    f=p/file
    t=f.read_text()
    assert t.count(anchor)==1, (file,anchor,t.count(anchor))
    marker='\n#if HOST_LIBNX\n\trd_nx_stage ("'+label+'");\n#endif\n'
    f.write_text(t.replace(anchor,anchor+marker if after else marker+anchor,1))
for anchor,label in [
    ("\tmono_interp_stub_init ();","mini_init: interpreter stub initialization"),
    ("\tmini_jit_init ();","mini_init: mini_jit_init"),
    ("\tmono_thread_info_runtime_init (&ticallbacks);","mini_init: thread info"),
    ("\tmono_arch_init ();","mini_init: arch init"),
    ("\tmono_trampolines_init ();","mini_init: trampoline initialization"),
    ("\tdomain = mono_init (filename);","mini_init: mono_init (CoreLib/domain load)"),
    ("\tmono_arch_finish_init ();","mini_init: arch finish"),
    ("\tmono_exceptions_init ();","mini_init: exception trampolines"),
    ("\tmini_gc_init ();","mini_init: GC setup"),
    ("\tregister_trampolines (domain);","mini_init: register trampolines"),
    ("\tmono_runtime_init_checked (domain, (MonoThreadStartCB)mono_thread_start_cb, mono_thread_attach_cb, error);","mini_init: runtime init checked"),
    ("\tmono_runtime_run_startup_hooks ();","mini_init: startup hooks"),
]:
    stage("mini/mini-runtime.c",anchor,label)
for anchor,label in [
    ("\tmono_gc_base_init ();","runtime_init: GC base"),
    ("\tmono_thread_init (start_cb, attach_cb);","runtime_init: thread init"),
    ("\tmono_component_diagnostics_server ()->init ();","runtime_init: diagnostics"),
    ("\tmono_gc_init ();","runtime_init: GC/finalizer startup"),
]:
    stage("metadata/appdomain.c",anchor,label)
stage("mini/aot-runtime.c","\tassembly->image->aot_module = amodule;","AOT module attached (not managed invocation)",True)
f=p/"mini/aot-runtime.c"
t=f.read_text()
# Never load an external native AOT sidecar in the static-only experiment.
sidecar_anchor="\tsofile = NULL;\n\n\tfound_aot_name = NULL;"
assert t.count(sidecar_anchor)==1
t=t.replace(sidecar_anchor,'#if HOST_LIBNX\n\tif (!info) {\n\t\trd_nx_stage ("AOT module not registered; metadata-only:");\n\t\trd_nx_stage (assembly->aname.name);\n\t\tassembly->image->aot_module = AOT_MODULE_NOT_FOUND;\n\t\treturn;\n\t}\n#endif\n'+sidecar_anchor,1)
anchor="\tassembly->image->aot_module = amodule;"
t=t.replace(anchor,anchor+'\n#if HOST_LIBNX\n\trd_nx_stage (assembly->aname.name);\n#endif',1)
anchor="mono_aot_get_trampoline_full (const char *name, MonoTrampInfo **out_tinfo)\n{"
assert t.count(anchor)==2
t=t.replace(anchor,anchor+'\n#if HOST_LIBNX\n\trd_nx_stage ("AOT trampoline lookup:");\n\trd_nx_stage (name);\n#endif',1)
f.write_text(t)

PY
python3 "$root/trace_aot.py" "$runtime/src/mono/mono/mini/aot-runtime.c"
python3 "$root/patch_gc_thread.py" "$runtime"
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

