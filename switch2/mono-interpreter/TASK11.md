# Task 11 research (user-supplied summary, not the original files)
Local AI audited pinned MIT exelix11/dotnet_runtime 289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7; reported 81 static rows in ARM64_PUBLICATION_SITES.csv (not attached). It could not access private RimDroid-NX2 branch. No Switch 2 test by local AI.
- driver.c mono_jit_init_version -> mini-runtime.c mini_init -> mono_ee_interp_init, code manager, callbacks, mono_arch_init. mono_runtime_invoke -> mono_jit_runtime_invoke -> interp_runtime_invoke -> mono_interp_exec_method.
- Native/interpreter bridges still emit ARM64 code, via mono_arch_get_interp_to_native_trampoline and mono_arch_get_native_to_interp_trampoline and related helpers.
- Existing ARM64 callsite, jump trampoline, code patch, debugger and direct-cache paths cannot be considered safe. Interpreter-only does not mean runtime thread-free.
- Broad net9.0 BCL and ICU from mono-nx rel-3 used rather than claiming minimal dependencies verified.
- .NET9 Mono != Unity Mono c11bc9adba5d9dcad976d64b295bca8424fa41cd. Target remains RimWorld 1.6.4633 rev1270; no game/Unity artifacts.
## Independently checked in pinned upstream source
| Site | Classification | v006 disposition |
|---|---|---|
| tramp-arm64.c:340,393,419,442,543,583,686,816,907 | fresh codegen via sized macro | existing exact publication adaptation retained |
| tramp-arm64.c:34,78 | live patch (callsite/jump trampoline) | explicit fail closed before write |
| tramp-arm64.c:43 | PLT GOT data write | not certified; block in staging experiment |
| mini-arm64.c:1292 | emit_thunk direct cache flush | block; no proven RW/RX relocation semantics |
| mini-arm64.c:1451 | mono_arch_patch_code_new | block NULL cfg (live patch); fresh cfg path still unaudited |
| mini-arm64.c:6897,6921 | debugger live patch | block before writes |
| mini-runtime.c:1532 | switch table old unsized finalize | old abort retained |
| utils/mono-codeman.c:987 | unsized publication | old abort retained |
| mini-runtime.h:721 | sized macro | retained exact range dispatch |
| all thread entry, GC runtime threads, exception helpers | cross-thread code entry/lifetime | unresolved; managed gate closed |
Source: https://github.com/exelix11/dotnet_runtime/tree/289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7/src/mono/mono
SDK contract: https://github.com/ouncebrew/kaihen/blob/main/libkaihen/JIT.md explicitly requires reader synchronization and reader-side RX instruction cache invalidation; publisher invalidation alone is insufficient. Merely using a mutex around publish or setting interpreter-only is not sufficient. No unverified assumption about affinity, thread migration or global cache coherence. Need audit all entry points and reader quiescence/lifetime before enabling init.
