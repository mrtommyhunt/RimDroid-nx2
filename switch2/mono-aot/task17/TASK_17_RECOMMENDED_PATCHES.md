# Task 17 — Recommended Patches (prioritized)

## Patch 1 (P0): GC non-exec mprotect guard fix
File: `task17_artifacts/gc_mprotect_fix.patch`
Target: `switch2/mono-aot/source_rebuild.sh`

Why:
- Current injected guard blocks all `WRITE|DISCARD` mprotect outside fake heap.
- `GC.Collect()` -> SGen STW -> `mono_memory_barrier_process_wide()` -> RW/NONE mprotect on helper page outside fake heap -> abort.

Behavior:
- Keep hard block for `EXEC|JIT`.
- Allow non-exec data protection transitions outside fake heap with diagnostic log.
- No change to JIT publication/guard architecture.

Hardware test after patch:
- Rebuild v0.0.11 NRO with same pinned runtime revision `289cdaa...`.
- Run only `Collect`; require returned `42` and no guard line.
- Then full stress suite.

## Patch 2 (P0): mprotect caller instrumentation
Target: injected guard in `utils/mono-mmap-libnx.c`.

Add log fields:
- `caller return address` (`__builtin_return_address(0)`)
- `addr`, `length`, `flags`
- inside/outside fake heap
- stage reason.

Hardware test:
- Confirm GC RW/NONE logs are the only outside-heap calls.
- Any outside-heap call with EXEC/JIT remains fatal.

## Patch 3 (P0): threading breadcrumbs
Target: `source_rebuild.sh` staging hooks + trampoline guard sites.

Add stage logs around:
- `mono_thread_platform_create_thread` (pthread create result)
- thread attach/detach callbacks
- `mono_arch_create_specific_trampoline`, generic trampoline creation
- guarded `mono_arch_patch_callsite/plt/jump_trampoline/emit_thunk` calls (log target/address before abort)
- stack guard setup (`mini-exceptions.c`) mprotect calls.

Do not remove guards; only log before fail-closed paths.

## Patch 4 (P1): native->Mono thread attach fixture
New fixtures in `switch2/mono-aot`:
- managed `ThreadProbe.Ping()` returns 42.
- native libnx thread calls `mono_thread_attach(domain)`, invokes `Ping`, `mono_thread_detach`, returns result.
- Run before managed `System.Threading.Thread` stress to isolate attach/safepoint issues.

## Patch 5 (P1): AOT compiler fail-closed fix
Target: pinned .NET 9 Mono `src/mono/mono/mini/aot-compiler.c` `emit_class_name_table()`.

Replace silent `continue` on failed class/name lookup with visible build failure or compiler-side metadata fallback. Do not rely on runtime direct-token fallback in production.

## Patch 6 (P2): Unity Mono libnx2 threading port
Target: Unity Mono `c11bc9ad`:
- `unity/libnx2/libnx2_thread_info.c`: real yield, stack bounds, thread id/registration.
- `mono/utils/mono-threads-posix.c` (if used): non-exec memory barrier workaround; no exec mprotect.
- add libnx2 config/sdmc path mapping in `libnx2_mono_support.c`.

## Patch 7 (P2): Unity engine loader bridge
Only after ARM64 Unity binary is available:
- implement symbol resolver for `il2mono_*` and libc/libnx shims.
- custom ELF loader with RX/RW separation, no RWX.
- no-op shims only for provably unused symbols with logging + fail counter.

## Patch integrity / licensing
- Keep each patch in `task17_artifacts/`, with source revision noted.
- Do not patch proprietary Unity/RimWorld files.
- Preserve GPL/MIT headers from original sources.
