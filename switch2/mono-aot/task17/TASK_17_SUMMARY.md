# Task 17 Summary (RimDroid-NX2 / Switch 2)

## Evidence labels
- **Static analysis**: source inspected locally.
- **Local execution**: command run on this macOS host.
- **Cross-compilation/build attempt**: not run locally (no devkitA64/libnx toolchain in PATH).
- **Switch 2 hardware execution**: user-reported only; not independently reproduced by assistant.

## Scope completed (local)
- Inspected v0.0.11 source (`/Users/tommyhunt/Downloads/RimDroid-nx2-switch2-mono-v0.0.11`, not a git repo) and created an isolated git working copy from `https://github.com/mrtommyhunt/RimDroid-nx2` branch `switch2/mono-v0.0.11` at `626ec51` (`/private/var/folders/qj/6m0ffjgx2453ldctvlhncjjc0000gn/T/opencode/research/RimDroid-nx2-v0.0.11-git`, local branch `task17-local-experiment`).
- Audited GC `mono_mprotect` guard vs pinned .NET 9 Mono runtime behavior (SGen/threads/hazard-pointer/stack-guard/aot-runtime mprotect call sites).
- Audited threading/AOT trampoline path from v0.0.11 `main.c`, `probe_runtime.inc`, `stress/Stress.cs`, and cross-thread experiment.
- Inspected latest v0.0.11 GitHub Actions runs via GitHub API; build logs artifact download was not available anonymously (404 from logs endpoint).
- Audited Unity Mono `c11bc9ad` source for ARM64/Switch-like constraints and identified first-port files.
- Audited RimWorld 1.6.4633 managed closure and Unity import surface (from existing local matrices/manifests).
- Produced Task 17 deliverables and saved patch/scripts/artifacts under `task17_artifacts/`.

## Key findings
1. **GC blocker root cause (high confidence, static analysis):** `source_rebuild.sh` injects a guard into `utils/mono-mmap-libnx.c:mono_mprotect` that blocks any `MONO_MMAP_WRITE|MONO_MMAP_DISCARD` protection change outside the fake heap. `GC.Collect()` triggers SGen STW/scan; when interpreter mark callback is active (`sgen_client_scan_thread_data`), Mono calls `mono_memory_barrier_process_wide()` (`mono-threads-posix.c`) which toggles a helper page `READ|WRITE` then `NONE` via `mono_mprotect`. On HOST_LIBNX that helper page is allocated by `__libnx_aligned_alloc` (outside fake heap), so the first `READ|WRITE` mprotect hits the injected guard and aborts with `BLOCKED: protection change outside fake heap`. This matches the user-reported hardware symptom exactly.
2. **GC fix direction (safe):** keep the absolute EXEC/JIT block; relax only the non-exec outside-fake-heap block. Non-exec RW<->NONE transitions on system/libnx pages do not create executable memory. Add logging and an allowlist-oriented comment; do not permit EXEC/JIT.
3. **Threading crash (partially diagnosed):** v0.0.11 stress invokes managed `Threading()` which creates/starts/joins a `System.Threading.Thread`. The last reported log was generic/delegate trampoline/AOT lookup activity; this is consistent with missing/unhandled AOT trampoline publication/patch paths or thread-start delegate trampoline behavior, but the final crash site is not proven without a device log/backtrace. The existing source-rebuild guards block live ARM64 callsite/jump/PLT/thunk/breakpoint patching and executable reservations; any runtime path that reaches them will `rd_nx_block`/abort. Thread startup also exercises signal/stack/safepoint paths.
4. **AOT compiler:** latest v0.0.11 workflow run `50096445535` (`626ec51`) failed at `Build instrumented source AOT cross-compiler` (job `source-cross-compiler-audit`), while `source-runtime-nro` succeeded. This confirms compiler-side AOT investigation is still blocked in CI by toolchain/build issue, not by the metadata repair script. The metadata-only name-table repair remains diagnostic-only.
5. **Unity Mono / engine loader:** no local ARM64 Android Unity libs; no devkitA64 toolchain; no Switch 2 hardware. Unity Mono source is present (`c11bc9ad`) and is the real migration target, but first executable milestone on this machine is limited to source audit + managed fixture compilation. Native Unity engine load cannot be executed here.

## What is proven vs not proven
- **Proven (static/local):** GC guard blocks non-exec mprotect outside fake heap; memory_barrier_process_wide uses such mprotect on libnx-allocated page; stress uses `GC.Collect()` and `new Thread(...).Start()/Join()`; v0.0.11 CI compiler job failed.
- **User-reported hardware:** 5/7 managed stress tests pass (Answer/Allocation/Exceptions/Generics/Reflection/Interop), GC blocked, Threading crashed.
- **Not proven:** actual on-device crash PC/backtrace for threading; Unity Mono build/runtime behavior on Switch 2; native UnityPlayer load; RimWorld boot.

## Recommended next implementation order
1. Apply GC mprotect ownership/intent fix in `source_rebuild.sh` (keep exec guard) and add targeted debug logging around `mono_mprotect` caller/prot/addr/len.
2. Rebuild v0.0.11 source runtime NRO and rerun managed GC test only, then GC+threading separately.
3. Instrument threading: stage logs around thread create/start/attach, delegate trampoline creation, `mono_arch_create_specific_trampoline`/`mono_arch_patch_callsite` paths, and signal/stack guard setup; add a minimal native->Mono thread attach test.
4. Fix AOT cross-compiler CI build (llvm-ar/host tool deps as indicated by run name/history) before any AOT-name-cache product decision.
5. Only after GC/threading/AOT are stable on .NET 9 Mono: start Unity Mono `c11bc9ad` `builds/libnx2/` bring-up with interpreter-only, no-JIT, no-execmem assumptions.
