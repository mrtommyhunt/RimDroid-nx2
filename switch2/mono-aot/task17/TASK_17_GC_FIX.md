# Task 17 — GC / `mono_mprotect` Fix (static analysis)

## Evidence label
- **Static analysis** of local sources.
- **User-reported Switch 2 hardware evidence** (not reproduced by assistant): GC test blocked with `BLOCKED: protection change outside fake heap` after `Invoking managed Collect via mono_runtime_invoke`.

## Observed symptom (user hardware report)
From v0.0.11 stress path (`switch2/mono-aot/stress/Stress.cs` -> `Collect()` calls `GC.Collect()`):
- managed tests before Collect passed: `Answer`, `Allocation`, `Exceptions`, `Generics`, `Reflection`, `Interop` (all returned `42`).
- log: `Invoking managed Collect via mono_runtime_invoke` then `BLOCKED: protection change outside fake heap`.

## Source path
1. `switch2/mono-aot/main.c` calls `mono_runtime_invoke(stress_method(image,"Collect"), NULL, NULL, &exc)`.
2. Managed `Stress.Collect()` allocates garbage and calls `GC.Collect()`.
3. Pinned .NET 9 Mono (exelix11 `dotnet_runtime` `289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7`) uses SGen. GC STW/scan path reaches `sgen_client_scan_thread_data()` (`src/mono/mono/metadata/sgen-mono.c`).
4. `sgen_client_scan_thread_data()` calls `mono_memory_barrier_process_wide()` when `gc_callbacks.interp_mark_func` is set (interpreter present; v0.0.11 uses `MONO_AOT_MODE_INTERP_ONLY`).
5. `mono_memory_barrier_process_wide()` (`src/mono/mono/utils/mono-threads-posix.c`) allocates `memory_barrier_process_wide_helper_page` via `__libnx_aligned_alloc(mono_pagesize(), mono_pagesize())` on `HOST_LIBNX` (outside fake heap), then does:
   - `mono_mprotect(helper_page, pagesize, MONO_MMAP_READ|MONO_MMAP_WRITE)` 
   - touches page
   - `mono_mprotect(helper_page, pagesize, MONO_MMAP_NONE)`
6. v0.0.11 `source_rebuild.sh` injects into `utils/mono-mmap-libnx.c:mono_mprotect`:
   - block if flags contain `MONO_MMAP_EXEC|MONO_MMAP_JIT` (intended)
   - block if flags contain `MONO_MMAP_WRITE|MONO_MMAP_DISCARD` and address/len is outside fake heap (`heap_start/total_memory`) (overbroad)
7. The first RW mprotect on the helper page is non-exec but outside fake heap => injected guard aborts with `BLOCKED: protection change outside fake heap`.

## Why this is plausible/high confidence
- The symptom string matches the injected guard exactly.
- The call occurs during GC (`Collect`) after managed invoke begins.
- `mono_memory_barrier_process_wide()` is a known SGen STW synchronization mechanism and is compiled for HOST_LIBNX.
- Helper page is explicitly allocated by `__libnx_aligned_alloc`, not by fake-mmap heap.
- No SGen source in `src/mono/mono/sgen` calls `mono_mprotect` directly; the relevant mprotect comes from thread barrier path.

## Other mprotect call sites audited (pinned .NET 9 runtime)
- `mini/mini-exceptions.c` stack overflow guard: `MONO_MMAP_NONE` then `READ|WRITE` (non-exec) — can also be outside fake heap depending stack allocation; currently would be blocked by same overbroad guard.
- `utils/hazard-pointer.c`: `MONO_MMAP_READ|MONO_MMAP_WRITE` when growing hazard table (non-exec) — would also be blocked.
- `utils/mono-threads-posix.c`: process-wide memory barrier helper page (non-exec) — confirmed blocker.
- `mini/aot-runtime.c`: makes pages `READ|WRITE|EXEC` — must remain blocked/fail-closed.
- ARM/x86 breakpoint pages: non-exec/exec toggles — not expected on arm64 Switch path but must remain guarded.
- No direct `mono_mprotect` in `src/mono/mono/sgen/*.c`.

## Minimal safe patch
Patch file: `task17_artifacts/gc_mprotect_fix.patch` (applies to `switch2/mono-aot/source_rebuild.sh`).

Behavior:
- **Still blocks** any `EXEC|JIT` mprotect (absolute).
- **Allows** non-exec protection transitions (`READ/WRITE/NONE/DISCARD` combos without EXEC/JIT) even when outside fake heap.
- Logs outside-fake-heap non-exec transitions via `rd_nx_stage` for diagnosis.
- Does **not** add executable mappings, does **not** alter JIT publication path.

## Why this is acceptable for static-only safety
- Static-only executable-memory safety requires that no writable->executable or executable mapping/protection be created. RW<->NONE on data pages does not grant execute permission.
- The fake-heap boundary is still enforced for executable intents and for fake-mmap ownership; this patch only removes an overbroad denial for data-only protection changes.

## Additional instrumentation recommended (hardware)
- Temporarily log all `mono_mprotect` calls in libnx build: addr,len,flags,caller (return address) and whether inside fake heap.
- Confirm GC.Collect reaches completion and logs `Managed Collect ... result=42`.
- Then rerun full stress sequence to ensure no later guard trips.

## Not fixed by this patch
- Threading crash (separate path).
- Any actual need for executable remap (would require audited publication API, not mprotect).
- Upstream AOT compiler name-table omission.
