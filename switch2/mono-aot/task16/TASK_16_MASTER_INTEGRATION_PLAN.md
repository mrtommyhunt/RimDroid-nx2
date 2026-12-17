# Task 16 master integration plan

## Objective

Define the research-only dependency-ordered path from **RimDroid-NX2 v0.0.10** to a native Unity Mono `c11bc9adba5d9dcad976d64b295bca8424fa41cd` runtime on Switch 2, then to a first playable RimWorld `1.6.4633 rev1270` colony.

This plan is a decision and acceptance document only. It does not modify original game files, Unity binaries, managed assemblies, CI workflows, branches, NROs, or any proprietary artifact. No commits or pushes were made.

## Evidence legend

- **V-SRC** — verified local source inspection by the assistant.
- **V-BIN** — verified local binary/artifact inspection by the assistant.
- **E-LOC** — executed local scan/test by the assistant.
- **U-HW** — user-reported hardware result; not independently executed by the assistant.
- **H** — hypothesis or candidate command/flag that must be validated before use.
- **NA** — not available locally; explicitly recorded as a limitation.

## Decision summary

1. **v0.0.10 is a diagnostic success, not a Unity port.** The user reports a genuine managed `Probe.Answer()` invocation returning boxed Int32 `42` with guards enabled (**U-HW**). The assistant has no captured hardware log and cannot independently attest to that run (**NA**).
2. **.NET 9 Mono is groundwork only.** RimDroid v0.0.9/v0.0.10 used .NET 9 Mono `289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7`; corlib, BCL, AOT objects, ICU data, config layout, and build flags do not transfer to Unity Mono.
3. **The AOT name cache is root-caused at compile time.** The exact `Probe.dll` contains TypeDef row 2, but the AOT object emitted only row 1. `emit_class_name_table()` silently skips rows when `mono_class_get_checked()` fails (**V-BIN**, **V-SRC**). Unity Mono has the same silent-skip pattern.
4. **Never ship an AOT object with an incomplete class-name table.** Fail the AOT compile on skipped TypeDef rows or emit the table from raw metadata. See `AOT_NAME_CACHE_ROOT_CAUSE.md`.
5. **Direct checked token lookup is diagnostic only.** It is acceptable after verified metadata identity plus a verified AOT miss with no error; it is not a production substitute for a correct name table.
6. **Executable-memory guards stay armed.** Fail closed on dynamic executable allocation, publication, live patching, wrong owner, reader-lease violation, unsized flush, or unexpected JIT backend.
7. **The real target is Unity Mono `c11bc9ad...` with a Unity profile.** Build new corlib/BCL/ICU/AOT artifacts; do not copy v0.0.10 artifacts.
8. **First playable colony is the last gate, not the starting assumption.** RimWorld managed metadata shows Reflection.Emit, Burst, Steamworks P/Invoke, Android JNI module, and large `Assembly-CSharp.dll` surface (**E-LOC**).

## Deliverable index

| File | Purpose |
|---|---|
| `TASK_16_MASTER_INTEGRATION_PLAN.md` | This dependency-ordered roadmap, gates, and stop conditions. |
| `UNITY_MONO_SWITCH2_BUILD.md` | Isolated Unity Mono host/cross build, AOT command shapes, GUID checks, and Unity-specific constraints. |
| `UNITY_ARM64_IMPORT_MATRIX.csv` | 90 il2mono Mono imports mapped to Unity Mono source/header/visibility and Horizon substitutions. |
| `RIMWORLD_MANAGED_COMPATIBILITY.csv` | Local RimWorld managed-assembly metadata scan with risk and required actions. |
| `AOT_NAME_CACHE_ROOT_CAUSE.md` | Exact compiler/runtime evidence and production fix options. |
| `IMPLEMENTATION_PATCHES.md` | Proposed isolated patches mapped from v0.0.10 to Unity Mono source anchors. |

## Verified starting state

### Source pins

| Component | Pin / location | Evidence |
|---|---|---|
| Unity Mono | `c11bc9adba5d9dcad976d64b295bca8424fa41cd` | **V-SRC** |
| .NET 9 Mono groundwork | `289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7` | **V-SRC** |
| v0.0.10 | `4761869373e1bea8a74da4e51adc3e68975e9d8f` | **V-SRC** |
| RimWorld | `1.6.4633 rev1270` | **V-BIN** |
| Local RimWorld path | `/Users/tommyhunt/Documents/Rimworld (1.6.4633, Linux)` | **V-BIN** |
| Local `UnityPlayer.so` | x86-64 ELF only | **V-BIN**, **NA** for ARM64 |
| Unity corlib GUID | `1A5E0066-58DC-428A-B21C-0AD6CDAE2789` | **V-SRC** |

### Exact AOT evidence

From v0.0.10 `V009_PROBE_AUDIT.txt` (**V-BIN**):

- Probe SHA-256: `9b3ec6ac9db384eddb41c3cad6a4be8393e5175200cecd09796c05da11962de4`
- MVID: `6b9b950a-b1a1-4777-874f-9a397a17d9cd`
- TypeDef rows: `1` = `.<Module>`, `2` = `RimDroidNX2.Probe`
- MethodDef row: `1` = `Answer`, signature `00 00 08` (`I4` return, no args)
- AOT `class_name_table`: 11 buckets, only entry `(row=1, next=0)`
- `Probe cache entry present False`
- AOT GUID matches Probe MVID

Conclusion: the runtime failure is not caused by a stale assembly. The compiler omitted the target TypeDef.

### Unity source anchors

- `mono/mini/aot-compiler.c:11028-11104` — Unity `emit_class_name_table()` with silent `continue` on `!klass`.
- `mono/mini/aot-runtime.c:2859-2955` — AOT callback hashes `name_space.name`, returns definite miss with `*klass = NULL`.
- `mono/metadata/class.c:3284-3299` — AOT callback runs before normal name-cache initialization.
- `mono/metadata/class.c:3443-3452` — public `mono_class_from_name()` cleans up error.
- `mono/mini/mini-runtime.h:642` — `MINI_END_CODEGEN` calls `mono_codeman_disable_write()`.
- `mono/mini/tramp-arm64.c` and `mono/mini/mini-arm64.c` — live patch/thunk/breakpoint sites requiring static-only guards.
- `configure.ac` — ARM64 mapping, `unityjit`, `unityaot`, cross offsets, corlib GUID.

## Dependency graph

```text
P0 Evidence freeze
  |
  +--> P1 Unity Mono host build
  |      |
  |      +--> P2 AOT emitter fix + fixtures
  |             |
  |             +--> P3 ARM64 cross offsets + cross AOT artifacts
  |                    |
  +--> P4 Static-only runtime safety port <----- v0.0.10 patch model
                       |
                       +--> P5 il2mono ABI bridge + Horizon substitutions
                              |
                              +--> P6 On-device Unity Probe
                                     |
                                     +--> P7 Unity config/profile bring-up
                                            |
                                            +--> P8 RimWorld managed-risk closure
                                                   |
                                                   +--> P9 First playable colony
```

P1 and P4 can be prepared in parallel after P0. P5 can be statically prepared before P3 but must not be bound until exact ARM64 exports are available. P6 onward requires Switch 2 hardware and a captured log.

## Phase gates

### P0 — Evidence freeze and isolation

**Objective:** prevent mixing v0.0.10/.NET 9 evidence with Unity evidence.

**Actions**
- Freeze pins listed above and record exact commit hashes.
- Preserve all six Task 16 deliverables in the workspace root.
- Record unavailable items: Switch 2 hardware, kaiHEN runtime, devkitA64/libnx toolchain, ARM64 Unity binaries, captured v0.0.10 hardware log, Unity cross build, Unity AOT objects.
- Mark v0.0.10 success as **U-HW** in every downstream document.

**Acceptance**
- No original RimWorld/Unity file modified.
- No artifact copied from .NET 9 into a Unity build path.
- Every claim carries an evidence label.

**Stop conditions**
- Any request to bypass a guard or license check.
- Any plan that relies on native code returning `42`.

### P1 — Unity Mono host build and host Probe

**Objective:** prove the Unity source revision and Unity-profile Probe path before cross compilation.

**Actions**
- Clone Unity Mono into an isolated workspace and check out `c11bc9ad...`.
- Review `configure --help`; record exact configure command.
- Build host Mono with `unityjit`/`unityaot` and SGen, without Boehm.
- Assert `config.h` corlib GUID `1A5E0066-58DC-428A-B21C-0AD6CDAE2789`.
- Build a **new Unity-profile** `Probe.dll`; do not reuse the .NET 9 DLL.
- Verify MVID, TypeDef row 2, MethodDef row 1, signature, and SHA-256 with `System.Reflection.Metadata`.
- Run host-only checked lookup/invoke test using Unity APIs.

**Acceptance**
- Host `mono --version` recorded.
- Unity-profile Probe metadata recorded and differs from the .NET 9 Probe hash unless independently proven identical; identity is derived from the Unity build, not assumed.
- Checked lookup logs `MonoError` state and invocation returns genuine managed `42` host-side.
- No `DISABLE_AOT` and no dropped interpreter/AOT subsystem in `config.h`.

**Stop conditions**
- Wrong commit.
- Wrong corlib GUID.
- AOT disabled.
- Reuse of .NET 9 Probe, corlib, or BCL.

**References:** `UNITY_MONO_SWITCH2_BUILD.md`, `IMPLEMENTATION_PATCHES.md` P2/P4/P6.

### P2 — AOT emitter fix and regression fixtures

**Objective:** eliminate silent class-name-table omission.

**Actions**
- Apply P0a fail-closed gate at minimum; prefer P0b raw-metadata emission.
- Add positive fixture: static type in non-empty namespace; assert every top-level TypeDef is emitted.
- Add negative fixture: force class-load failure; assert AOT compile aborts with token and `MonoError` text.
- Add nested-type fixture: confirm runtime `Outer+Nested` split semantics are preserved.
- Add zero-table-size guard in `mono_aot_get_class_from_name()`.

**Acceptance**
- Positive fixture: emitted TypeDef count equals PE top-level TypeDef count after documented nested exclusions.
- Negative fixture: no partial AOT object emitted.
- `class_name_table` bucket count nonzero.
- Runtime lookup semantics use `namespace.name` for top-level classes and outer type for nested classes.

**Stop conditions**
- Any commit that still silently `continue`s on `!klass`.
- Any AOT object with missing top-level TypeDef rows.
- Any guard disabled to make the fixture pass.

**References:** `AOT_NAME_CACHE_ROOT_CAUSE.md`, `IMPLEMENTATION_PATCHES.md` P0/P1.

### P3 — Switch 2 cross offsets and ARM64 AOT artifacts

**Objective:** produce auditable Unity ARM64 AOT objects.

**Actions**
- Add a Switch 2 ABI entry to Unity `offsets-tool.py`; do not reuse Linux offsets blindly.
- Generate offsets with devkitA64/libnx headers and record libclang/compiler versions and header SHA-256.
- Cross-configure Unity Mono for `aarch64-none-elf` with the generated offsets header.
- Validate `--aot=help`, `interp`, `static`, `tool-prefix=`, and `outfile=` through actual source/build output.
- AOT-compile Unity-profile Probe and corlib with the fixed emitter.
- Audit ELF machine/type, W+X sections, relocations, symbols, GUID, trampolines, and class-name table.
- Generate registration headers from actual `nm` output.

**Acceptance**
- Every object: SHA-256 recorded, AArch64 REL, no W+X, no TEXTREL after final link.
- `mono_aot_module_*_info` symbols extracted from real objects.
- Corlib contains required interpreter/native trampolines for this Unity build.
- AOT GUID matches the Unity-built image MVID.
- No .NET 9 AOT evidence reused.

**Stop conditions**
- Missing `--aot=interp`.
- Missing ARM64 target.
- Cross offsets mismatch.
- Separate `mono-aot-cross` target assumed but not present; validate the configured `mono --aot` driver instead.
- AOT cache row omission.

**References:** `UNITY_MONO_SWITCH2_BUILD.md` Stages 2-3.

### P4 — Static-only runtime safety port

**Objective:** port the v0.0.10 safety model to Unity Mono source.

**Actions**
- Implement a libnx code-manager backend with exact-range one-shot publication, owner checks, reader lease, close checks, and unsized-flush abort.
- Wire sized publication through Unity `MINI_END_CODEGEN(buf,size,type,arg)`.
- Guard Unity live-write sites: `tramp-arm64.c:33/41/50`, `mini-arm64.c:843/1008/5495/5519`, `mini.c:2331`, `mono-codeman.c:533`.
- Block executable `mono_valloc`, `mono_valloc_aligned`, and `mono_mprotect` outside the owned backend.
- Preserve Unity signature `mono_arch_patch_code_new(cfg, domain, code, ji, target)`; do not reuse v0.0.9 four-argument patch text.

**Acceptance**
- Every guarded path has a stable `BLOCKED: ...` reason.
- No dynamic executable allocation, publication, live patch, or reader-lease violation in any passing run.
- Unsized cache flush always aborts.

**Stop conditions**
- A guard removed for convenience.
- A path passes because the guard was bypassed.

**References:** `IMPLEMENTATION_PATCHES.md` P3.

### P5 — il2mono ABI bridge and Horizon substitutions

**Objective:** define the native layer that serves Unity's Android Mono ABI on Switch 2.

**Actions**
- Use `UNITY_ARM64_IMPORT_MATRIX.csv` as the 90-export checklist.
- Verify each symbol against the actual built Unity Mono ARM64 library, not source text alone.
- Fail closed on missing or mismatched symbols.
- Replace `android/log.h` with the loader stage logger.
- Replace JNI with the loader JNI shim.
- Map bionic/pthread assumptions to libnx pthread behavior; verify TLS, affinity, signals, and finalizer startup.
- Replace Android plugin loading with loader `dlopen`/symbol/close fallback.
- Use Unity-profile config paths; no Android path assumptions.
- Audit license compatibility for reused loader/rehost code.

**Acceptance**
- Exact 90-symbol bind table recorded with source path/header/visibility from the matrix.
- Every high-risk Unity-specific or plugin/dl symbol has an explicit bind result.
- No missing symbol is stubbed with a fake implementation.
- License review recorded before any combined distribution.

**Stop conditions**
- Fake export returning constant data.
- Unlicensed code copied from repositories with no top-level license.
- GPLv2 kaiHEN component distributed without compatibility review.

**References:** `UNITY_ARM64_IMPORT_MATRIX.csv`, `UNITY_MONO_SWITCH2_BUILD.md` Stage 6-7.

### P6 — On-device Unity Probe

**Objective:** reproduce the managed invocation with Unity artifacts and guards enabled.

**Actions**
- Fresh homebrew process; record build/runtime SHA-256 manifest.
- SDK JIT backend preflight; close preflight mapping.
- Dependency presence check without load.
- Set `MONO_AOT_MODE_INTERP` before runtime init.
- Register only audited Unity AOT modules.
- Arm static-only guards before config/runtime init.
- Open Unity-profile Probe; log image identity and MVID.
- Decode TypeDef/MethodDef rows.
- Checked name lookup with `MonoError` logging.
- Public lookup comparison.
- Verified-miss-only checked token lookup.
- Class identity/init and method flags/signature checks.
- `mono_runtime_invoke()`; exception class check; boxed `System.Int32` check; unbox and compare `42`.

**Acceptance**
- Ordered stage log ends in `GENUINE MANAGED INVOCATION PASS`.
- No guard abort, unexpected JIT backend, live patch, or `MonoError` hidden.
- Target class token is `0x02000002`; method token `0x06000001`; static `Int32 Answer()`; `exc == NULL`; unboxed value `42`.

**Stop conditions**
- Any class lookup failure without metadata row.
- Definite miss without trace verification.
- Direct token fallback without checked identity.
- Reader-lease, publication, owner, or thread/signal anomaly.

**References:** `UNITY_MONO_SWITCH2_BUILD.md` Stage 5, `IMPLEMENTATION_PATCHES.md` P2/P4.

### P7 — Unity config/profile bring-up

**Objective:** start a minimal Unity-configured runtime with no game assemblies.

**Actions**
- Create a new Unity config; do not copy v0.0.10 `config.ini` verbatim.
- Set Unity-profile managed/config directories.
- Verify loaded corlib GUID against `1A5E0066-58DC-428A-B21C-0AD6CDAE2789`.
- Use only Unity BCL/facades and Unity-approved ICU data.
- Do not use `lib_net9.0`, `framework_net9.0`, `System.Private.CoreLib.dll`, or .NET 9 `System.Runtime.dll`.
- Keep `default_assembly` unset until Probe passes.

**Acceptance**
- Runtime initializes with no game assembly loaded.
- Corlib identity and config paths logged.
- No .NET 9 artifact present in the Unity config path.

**Stop conditions**
- Wrong corlib GUID.
- Missing ICU/BCL file.
- Runtime auto-loads game assemblies during bring-up.

**References:** `IMPLEMENTATION_PATCHES.md` P6.

### P8 — RimWorld managed-risk closure

**Objective:** handle known managed/native surface before attempting startup.

**Actions**
- Work from `RIMWORLD_MANAGED_COMPATIBILITY.csv` (**E-LOC**, static metadata only).
- Audit `Assembly-CSharp.dll`: 16,149 types, 90,711 methods, 26 AssemblyRefs, Reflection.Emit, `Activator.CreateInstance`, `AppDomain`, `GetTypes`, Burst, and SteamAPI indicators.
- Audit `com.rlabrecque.steamworks.net.dll`: 497 types, 3,015 methods, 941 P/Invokes into `steam_api`/`sdkencryptedappticket`.
- Verify local Plugins: only `lib_burst_generated.so` and `libsteam_api.so` exist.
- Verify `RuntimeInitializeOnLoads.json` early init: Burst direct-call initializer, Unity.Collections Burst initializer, metadata injector, job reflection registration.
- Provide audited ABI substitutions or prove uncalled for `System.Native`, `__Internal` Brotli, Win32/GDI/ODBC/X11 imports.
- Route `UnityEngine.AndroidJNIModule.dll` through the loader JNI shim.
- Verify interpreter/reflection-emit support or a documented static fallback.
- Verify `lib_burst_generated.so` compatibility with the ARM64 runtime.

**Acceptance**
- Each high-risk row in the compatibility CSV has a recorded resolution: mapped, shimmed, or proven uncalled.
- No game assembly is modified.
- Steam/licensing path does not bypass ownership or platform checks.

**Stop conditions**
- Patching game assemblies.
- Bypassing Steam/licensing.
- Treating metadata indicators as proof of runtime use without a trace.

**References:** `RIMWORLD_MANAGED_COMPATIBILITY.csv`, `IMPLEMENTATION_PATCHES.md` P7.

### P9 — First playable colony

**Objective:** reach the first stable managed startup and rendered colony.

**Order**
1. Load `Assembly-CSharp-firstpass.dll` with guards armed.
2. Load `Assembly-CSharp.dll` only after firstpass startup passes.
3. Confirm `RuntimeInitializeOnLoads` callbacks complete without unhandled exception.
4. Confirm input/render/audio shims initialize.
5. Confirm save/load paths and managed exception logging.
6. Create/render a colony.

**Acceptance**
- Startup logs captured.
- No guard violation.
- No unexpected JIT backend.
- No live executable patch.
- No modified game/Unity file.
- Input, Vulkan/display surface, audio, and Steam shim logs recorded.
- Managed exceptions logged with type/message, not synthesized.

**Stop conditions**
- Any managed exception that requires bypassing a guard.
- Any need to patch game IL/data.
- Any unlicensed or unaudited native dependency.

## Critical-path risk register

| Risk | Evidence | Mitigation | Gate |
|---|---|---|---|
| AOT class-name table incomplete | **V-BIN**, **V-SRC** | Fail-closed emitter or raw-metadata emission | P2 |
| Unity callback reports definite miss before metadata cache | **V-SRC** | Fix emitter; optional `table_size == 0` guard; trace misses | P1/P2/P6 |
| .NET 9 artifacts reuse | **V-SRC** | Separate workspace, corlib GUID check, new Unity-profile Probe | P0/P1 |
| Switch 2 cross offsets missing | **V-SRC**, **NA** | Add ABI entry; record header hash and tool versions | P3 |
| Missing exact Mono export | **H** until binary audit | 90-symbol matrix, `nm` audit, fail closed | P5 |
| Android/JNI/bionic assumptions | **V-SRC** | Loader shim and pthread/TLS verification | P5 |
| Reflection.Emit/Burst/Steamworks surface | **E-LOC** | Resolve each CSV row before game startup | P8 |
| Executable-memory guard bypass | **V-SRC** from v0.0.10 model | Static-only publication, sized end-codegen, blocked live patches | P4/P6/P9 |
| Hardware evidence gap | **U-HW**, **NA** | Require captured log before declaring device pass | P6 |

## Acceptance evidence bundle

For every passing phase, store:

- exact source commit/HEAD;
- exact configure/build command and full log;
- SHA-256 of every built artifact;
- corlib GUID check output;
- `System.Reflection.Metadata` Probe audit;
- AOT ELF header/section/relocation/symbol dumps;
- class-name-table row audit;
- `nm`/`nm -D` export audit for the 90 imports;
- on-device ordered stage log;
- guard violation count (must be zero);
- license review record for reused code.

## Global stop conditions

Stop immediately if any of the following occurs:

1. A guard is disabled, lifted, or bypassed to obtain a pass.
2. Native code substitutes for a managed result.
3. A class token is used without exact MVID/TypeDef/MethodDef verification.
4. A stale or incomplete AOT cache is accepted.
5. .NET 9 corlib/BCL/AOT/ICU artifacts appear in the Unity chain.
6. A game assembly, Unity binary, or proprietary asset is modified.
7. Licensing/platform checks are bypassed.
8. A repository with no verified license is copied into a distributed artifact.
9. Hardware success is claimed without a captured log labeled as assistant-verified.

## Current limitations

- No Switch 2 hardware, kaiHEN runtime, devkitA64/libnx toolchain, or device logs are available to the assistant (**NA**).
- No Unity Mono cross build was executed here (**NA**).
- No ARM64 Android/Unity `UnityPlayer.so`, `libunity.so`, or `libil2cpp.so` is available locally; the only local `UnityPlayer.so` is x86-64 (**V-BIN**, **NA**).
- No captured v0.0.10 hardware log file was found in the clone; success remains **U-HW**.
- `readelf`, `gh`, `monodis`, and `ilspycmd` were unavailable locally; equivalent Python/metadata tooling was used where possible.
- The exact underlying `MonoError` that caused TypeDef row 2 to be skipped was discarded by the compiler and is not recovered.

## Final statement

The highest-value work is not to broaden the diagnostic fallback. It is to make AOT name-table generation complete and auditable, then carry v0.0.10's guard model into Unity Mono with Unity-built artifacts. Only after the Unity Probe passes under those conditions should RimWorld managed compatibility and first-colony bring-up be attempted.
