# Task 17 — Shortest Technically Sound Plan to First Native RimWorld Boot (Switch 2)

## Evidence label
- **Planning/static analysis** based on local v0.0.11 source, .NET 9 Mono source, Unity Mono `c11bc9ad` source, and local RimWorld 1.6.4633 install metadata.
- **No hardware execution by assistant.**

## Non-negotiable constraints
- No RWX / no executable mprotect / no live ARM64 code patching outside audited static publication path.
- Preserve static-only executable memory guards.
- Do not redistribute proprietary RimWorld/Unity binaries or patched game files.
- Hardware claims only when actually run on Switch 2.

## Phase 0 — Stabilize managed runtime substrate on Switch 2 (current blocker)
**Input:** v0.0.11 source + pinned .NET 9 Mono (`289cdaa5...`).
1. Apply GC `mono_mprotect` non-exec outside-fake-heap fix (`task17_artifacts/gc_mprotect_fix.patch`).
2. Add mprotect/thread trampoline instrumentation.
3. Hardware smoke sequence:
   - `Answer`
   - `Allocation`
   - `Collect`
   - `Exceptions`/`Reflection`/`Interop`
   - native->Mono attach test
   - `Threading` (managed `Thread.Start/Join`)
4. **Exit criteria:** all 7 managed stress tests pass on hardware with durable log; no guard trips.

## Phase 1 — Close AOT/compiler uncertainty
1. Fix CI cross-compiler build failure (latest v0.0.11 run `50096445535` failed in `source-cross-compiler-audit`).
2. Reproduce/inspect AOT `emit_class_name_table` MonoError behavior with instrumented compiler.
3. Land compiler-side fail-closed/fallback (no silent row omission).
4. Rebuild Probe/Stress/CoreLib AOT objects; verify class-name table contains required rows.
5. **Exit criteria:** AOT artifacts generated without post-hoc metadata repair; runtime no longer depends on direct token fallback.

## Phase 2 — Unity Mono `c11bc9ad` libnx2 bring-up (real migration target)
**Input:** Unity Mono `c11bc9ad` source.
1. Create/complete `builds/libnx2` build for arm64 Switch 2.
2. Port libnx2 thread info/yield/stack bounds; add memory-barrier workaround without exec mprotect.
3. Wire static-only codeman/publisher (reuse allocator model).
4. Build minimal Unity Mono runtime + smoke host NRO (interp-only/AOT-safe).
5. Run Probe/Stress equivalent on Unity Mono runtime.
6. **Exit criteria:** Unity Mono runtime initializes and passes same managed smoke tests as .NET 9 line.

## Phase 3 — Native Unity engine loader/integration (user-supplied binaries)
**Input:** user-supplied ARM64 Unity 2022.3.35f1 engine binary matching RimWorld.
1. Inventory exports/imports/entrypoints (`UNITY_ENGINE_SYMBOL_MATRIX.csv` to be completed from real binary).
2. Implement custom ELF loader (RX text via audited mapping, RW data non-exec, RELA relocations).
3. Implement `il2mono_*` bridge against Unity Mono `c11bc9ad`.
4. Stub only provably unused symbols; log+fail on unexpected critical calls.
5. **Exit criteria:** loader maps engine, resolves required symbols, reaches Unity init entrypoint without unresolved critical symbols.

## Phase 4 — RimWorld managed closure boot
**Input:** local RimWorld 1.6.4633 Linux managed/data (`RimWorldLinux_Data`).
1. Package managed closure (Assembly-CSharp, UnityEngine*, System*, mscorlib/netstandard as required by runtime profile).
2. Start with minimal scene/bootstrap: load assemblies, initialize Unity scripting, reach main menu/static constructor path.
3. Capture first-failure class/method/icall/symbol.
4. Iterate on missing icalls/shims/AOT metadata.
5. **Exit criteria:** first native RimWorld boot to logo/menu on Switch 2 (hardware-verified).

## Smallest next executable milestone now (no hardware needed)
- Build/validate managed fixtures on host (`dotnet build` done for Stress). 
- Prepare patched source-rebuild script and CI job to produce test NRO with GC fix.
- On first hardware run: validate `Collect` only.

## Top risks
- Unity 2022.3.35f1 player ABI mismatch (il2cpp vs il2mono expectations).
- Thread/signal/safepoint differences on libnx2.
- Missing Unity engine binary/symbol inventory.
- AOT metadata completeness beyond Probe/Stress (full RimWorld closure).
