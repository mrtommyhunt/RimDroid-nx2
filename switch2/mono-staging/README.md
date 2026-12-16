# v0.0.5 Mono staging publication experiment

Game target unchanged: RimWorld 1.6.4633 rev1270, Unity 2022.3.35f1,
Unity Mono c11bc9adba5d9dcad976d64b295bca8424fa41cd. The .NET 9 ARM64
Mono port is an intermediate research runtime, not Unity Mono.
Task 10 user-supplied summary independently confirms the exact stripped Android Mono revision;
the build flags/patch set were not found. It reports 140 rows including lazy/init symbols and
two libraries; actual CSV not attached, so do not claim a reconciled list. Its .NET 11 host
netstandard2.0 tests (reflection, exceptions, GC observation, strlen) are host-only;
the Unity-specific exports and Boehm/native/TLS/Android ABI remain unresolved.

## Observed blocker and design
v0.0.4 log confirms JIT type 0 vs required CodeMemory 1. See V004_HARDWARE.md.
The public kaiHEN [JIT guide](https://github.com/ouncebrew/kaihen/blob/main/libkaihen/JIT.md)
and [header](https://github.com/ouncebrew/kaihen/blob/main/libkaihen/include/kaihen.h)
describe a stable RX address with separate RW staging, explicit range publication, and
required synchronization/invalidation on other cores. No private service calls.

Pinned MIT sources: [mono-nx rel-3](https://github.com/exelix11/mono-nx/tree/fec057748af9121d5cf363e772e817908d57c191),
[dotnet_runtime libnx fork](https://github.com/exelix11/dotnet_runtime/tree/289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7).
Their public SDK (rel-3) hash 3248d136503e50af337b0ba373771d471fb48a85bf777b5010e570f47de2c098.
Original replacement C uses upstream JitAreaNode layout, bounded size/count, owner check,
initialized zero RX, exact SDK kaihenJitPublishRanges, rejects already published words and
out-of-bounds lengths. No live-code modification. Unsized old publication hooks abort.
No copied unlicensed port source.

## ARM64 audit
- mono-codeman-libnx.c rejects type 0 and flushes caches instead of explicitly publishing.
- mono-codeman.c translates RX/RW, but disable_write_ex calls an unsized flush. Source
  rebuild patch adds sized publication and rejects old unsized paths.
- mini-runtime.h MINI_END_CODEGEN_EX knows the size; source rebuild uses it.
- mini.c method-finalization knows code_len; source rebuild uses it.
- tramp-arm64.c generated generic/specific/unbox/rgctx and interpreter entry trampolines
  use macro paths. Its patch_callsite and patch_jump_trampoline also use these macros to
  change existing executable words; our conservative publication rejects overlaps.
- mini-arm64.c emit_thunk and method jump patch may flush directly; breakpoint set/clear
  use raw enable/disable, not safe on staging. create_thunk has existing RX/RW caveat.
- exceptions-arm64.c uses the codegen macros for exception helpers.
- Raw flush, existing-live code, AOT GOT/data writes, TLS/GC helper threads, nested codegen
  and cross-core entry remain to be audited. grep-generated inventory is not proof of safety.
  No managed initialization permitted until those issues are resolved.
  Source build is intentionally fail-closed, not a complete JIT port.

## Build tracks
1. Fast hardware diagnostic: compile actual replacement allocator from source against the
   SDK and pinned header; replace only the exact allocator object in the published
   libmonosgen static archive; compare exported symbols and verify archive/final ELF marker
   plus mono_jit_init and mono_runtime_invoke. Other objects and BCL remain prebuilt;
   NOT a whole-source rebuild. Runtime is linked, but managed execution explicitly blocked.
2. Independent full-source native runtime rebuild attempt: patched fork's mono.runtime
   cross build, using public SDK ICU as dependency; verifies rebuilt allocator and sized
   code manager marker in output archive. No fallback in this job. No fully source-built
   NRO until new archive/component compatibility and safety are validated.

## Hardware
Copy only switch/rimdroid-nx2-mono-v005.nro to SD /switch. No Unity/game files;
no managed runtime libraries required for this bounded test. Launch from a fresh session.
A: test allocator create, explicit publication of two separate known ARM64 functions
(42 and 43); unpublished neighbour stays zero, attempt to republish a live range must be
rejected, first RX remains unchanged, bounds rejected, close. + exit. Send v005 log.
No C# method is executed; do not equate native fixture values with managed results.
If missing range API, SDK failure, crash, or publication rejection, stop; preserve log.
