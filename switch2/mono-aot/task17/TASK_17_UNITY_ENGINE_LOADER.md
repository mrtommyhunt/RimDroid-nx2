# Task 17 — Native Unity Engine Loader / Integration Plan (static analysis)

## Evidence label
- **Static analysis only.** No ARM64 Android Unity `libunity.so`/`UnityPlayer.so` inspected locally (only x86-64 Linux `UnityPlayer.so` present in RimWorldLinux_Data). No Switch 2 hardware execution.

## Goal
Load/integrate the Unity 2022.3.35f1 native engine component on Switch 2 (ARM64, kaiHEN/libnx2 environment) with a native loader path compatible with static-only executable memory policy.

## What is known
- RimWorld target: `1.6.4633 rev1270`, Unity `2022.3.35f1` (from local install / prior tasks).
- Existing native import matrix baseline: `task17_artifacts/UNITY_ARM64_IMPORT_MATRIX.snapshot.csv` (90 unique `il2mono_*` symbols; no other non-libc imports in that audited Android blob). This matrix is **not** a full Unity engine symbol matrix; it covers only the il2mono import surface audited in Task 16.
- Current runtime prototypes load managed Probe/Stress via Mono runtime only; they do not load UnityPlayer.

## Loader architecture (proposed)

1. **Process/bootstrap (existing NRO model)**
   - NRO starts under kaiHEN/libnx2.
   - Initialize logging, sdmc paths, config, allocator/JIT publisher (static-only).

2. **Runtime core bring-up (before Unity engine)**
   - Initialize Unity Mono runtime (target fork `c11bc9ad`) in interpreter-only/AOT-safe mode.
   - Confirm no EXEC mprotect/JIT allocation/patch guards trip.

3. **Unity engine binary acquisition (must be user-supplied, not redistributed)**
   - Require ARM64 Unity player/shared object matching Unity 2022.3.35f1 and RimWorld build ABI.
   - Verify hash/provenance locally; record file hashes.

4. **Native loader**
   - Preferred: statically link engine stubs/wrapper into NRO if source/object form is available.
   - If dynamic load is unavoidable: use a custom ELF loader that maps segments into pre-reserved memory and applies RELA relocations manually.
     - **No RWX segments.**
     - Text segments must be mapped/read into RX via audited publication path only (or pre-mapped RX image) — never writable+executable.
     - Data/BSS writable, non-exec.
     - GOT/PLT relocations resolved to Switch 2 shims.

5. **Symbol resolution layer**
   - Build symbol table from Unity engine exports/import needs.
   - Resolve `il2mono_*` to RimDroid NX2 Unity-Mono bridge implementation.
   - Resolve libc/libm/pthread symbols to libnx2/newlib equivalents or shims.
   - Any missing symbol: log name, caller/object, and fail closed (no silent null stub for critical symbols).

6. **Unity boot handoff**
   - Provide Unity command-line/config paths (sdmc RimWorldLinux_Data).
   - Call Unity entrypoint after Mono/domain/config are ready.
   - Keep frame loop / applet lifecycle owned by Switch host.

## No-op / shim policy
- **Allowed only for provably unused symbols** with runtime logging and a hard fail counter if called.
- **Not allowed** for memory, thread, file, graphics init, scripting, or object lifecycle symbols without proof.
- Every shim must record: symbol name, arg summary (non-sensitive), call count, first caller return address where possible.

## Blockers
- No ARM64 Unity engine binary in workspace.
- No symbol dump tooling for target binary (`readelf`/`llvm-readelf` not installed; `nm` exists but no target binary).
- Actual Unity 2022.3.35f1 Android ARM64 binary may use il2cpp or different scripting backend than il2mono; must be confirmed before implementation.
- Switch 2 graphics/display/audio/input services need separate shims (not analyzed here).

## Smallest proof step (when binary available)
- Load ELF headers/segments only; print PT_LOAD layout, unresolved symbols count, and il2mono imports.
- Do not execute entrypoint until unresolved critical symbols are zero.
