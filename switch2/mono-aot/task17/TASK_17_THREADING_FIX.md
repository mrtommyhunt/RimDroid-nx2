# Task 17 — Threading / AOT trampoline crash (static analysis)

## Evidence label
- **Static analysis** of v0.0.11 sources and pinned .NET 9 Mono runtime.
- **User-reported Switch 2 hardware evidence** (not reproduced by assistant): Threading test crashed after logs including `System.Threading.Thread` metadata-only, `System.Threading` generic/delegate trampoline lookups, then unstable final line.

## Symptom (user report)
- Crash occurred in `Threading` stress test.
- Last visible logs included:
  - `AOT name-cache lookup: System.Threading.Thread (metadata-only)`
  - `AOT name-cache lookup: System.Threading (metadata-only)`
  - generic/delegate trampoline messages
- Final line unstable / not proven crash site.

## Relevant code paths

### Managed test
`switch2/mono-aot/stress/Stress.cs`:
```csharp
public static int Threading() {
    int seen = 0;
    Thread t = new Thread(() => { seen = 42; });
    t.Start();
    t.Join();
    return seen;
}
```
This exercises: delegate creation, Thread object allocation, thread creation/start/join, monitor/wait/signal internals, stack/GC registration, possibly generic trampolines for delegate invoke paths.

### v0.0.11 runtime host
`switch2/mono-aot/main.c`:
- sets `MONO_AOT_MODE_INTERP_ONLY`.
- registers static AOT modules (`System.Private.CoreLib.dll`, `System.Runtime.dll`, `Probe.dll`, `Stress.dll`).
- invokes selected stress methods via `mono_runtime_invoke`.
- has no thread-specific instrumentation except allocator/JIT hooks.

### Cross-thread experiment
`switch2/mono-cross-thread/main.c` is a **native fixture only** (not managed Threading). It validates cross-core read/lease/publish semantics for JIT ranges and explicitly blocks managed execution due to unaudited Mono-wide reader entry coverage.

## Likely contributing areas (ranked)

1. **AOT trampoline / specific trampoline patch path (high)**.
   - Pinned runtime ARM64 trampolines (`src/mono/mono/mini/tramp-arm64.c`, `mini-arm64.c`) create/patch trampolines. v0.0.11 source rebuild injects fail-closed guards:
     - `mono_arch_patch_callsite` -> `BLOCKED: live callsite patch`
     - `mono_arch_patch_plt_entry` -> `BLOCKED: unaudited PLT slot patch`
     - `mono_arch_patch_jump_trampoline` -> `BLOCKED: live jump trampoline patch`
     - `emit_thunk` -> `BLOCKED: unaudited thunk`
     - `mono_arch_patch_code_new` / breakpoints blocked
   - Delegate/generic trampoline resolution can hit these paths depending mode/AOT metadata. The observed "generic/delegate trampoline" logs align with this window.
   - If a blocked guard is hit, process aborts (`rd_nx_block` -> abort) after stage line; this can look like a crash.

2. **Thread start / runtime attach / signal/stack guard setup (medium-high)**.
   - `Thread.Start()` enters runtime thread creation (`mono_threads_platform_create_thread`/pthread). On Switch/libnx this depends on port's pthread/thread backend.
   - Stack overflow guard setup (`mini-exceptions.c`) calls `mono_mprotect` NONE/READ|WRITE on guard pages; under old guard this would block (same overbroad mprotect issue as GC) when guard page is outside fake heap. GC fix should be applied before threading retest.
   - Memory barrier process-wide also uses mprotect and runs in STW/thread coordination.

3. **SGen thread registration / STW interaction (medium)**.
   - Thread attach registers with SGen/handle stack; STW uses suspend signals. Any libnx-specific suspend signal limitation can crash.
   - Interpreter+GC callbacks may trigger `mono_memory_barrier_process_wide()`.

4. **AOT method lookup for Threading/ThreadStart delegate (medium)**.
   - Missing/corrupt AOT name-cache entries were already seen for Probe in v0.0.8-0.0.10. v0.0.11 repaired metadata for Probe/Stress DLLs offline, but runtime still may look up CoreLib methods/types through AOT tables. Logs show `System.Threading.Thread`/`System.Threading` metadata-only lookups (not necessarily fatal by themselves).

## What is NOT proven
- No stack trace/register dump/PC/signal was captured in provided logs.
- No proof that delegate trampoline patch guard was the exact terminal cause; only consistent with guard design and observed trampoline logs.
- No proof of libnx pthread incompatibility.

## Minimal safe patch plan

### Patch A (prereq): apply GC mprotect fix first
- Required because stack guard / memory barrier mprotect can also trip the same overbroad guard during thread startup/GC.

### Patch B: targeted instrumentation (no behavior change except logging)
Add `rd_nx_stage` breadcrumbs in rebuild script/source hooks around:
- `mono_thread_attach` / `mono_runtime_init_checked` / thread start callbacks.
- `mono_arch_create_specific_trampoline`, `mono_arch_create_generic_trampoline`, `mono_aot_get_cached_class_info`/`get_method_from_token` for `System.Threading*` and delegate trampolines.
- `mono_arch_patch_callsite/plt/jump_trampoline/emit_thunk` to log target/address before blocking.
- `mini_get_interp_callbacks`/delegate invoke wrapper resolution.
- pthread creation result and tid/core for worker thread.

Suggested patch file: `task17_artifacts/thread_trace.patch` (design; needs exact pinned-source anchors validated during build).

### Patch C: isolate with native-to-Mono thread attach test (new managed/native fixture)
- Keep existing cross-core native fixture.
- Add minimal managed method `Ping()` returning 42.
- From native pthread/libnx thread: call `mono_thread_attach(domain)`, invoke `Ping` via `mono_runtime_invoke`, detach, return result to main thread.
- Run before `System.Threading.Thread` test to separate "runtime attach/invoke on foreign thread" from "managed Thread object/start/join".

### Patch D: delegate trampoline handling (only after evidence)
- If logs prove blocked patchsite is specific trampoline publication for a read-only/AOT jump slot, implement an audited publish path (single writer, pre-publish mapping state, no live RX patch) or prebuild needed trampoline in AOT image.
- Do **not** remove guards globally.

## First runtime checks on hardware
1. Run with GC fix only, test `Collect` then `Threading` separately.
2. Run native-to-Mono attach test (no managed Thread).
3. Run managed Thread.Start/Join test.
4. Capture full log file and next-boot crash report if any; record last stage line.
