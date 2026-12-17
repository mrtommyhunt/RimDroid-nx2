# TASK 15 — Unity Mono migration and build plan

## Scope

Target: legally owned PC RimWorld `1.6.4633 rev1270` / Unity `2022.3.35f1`.

This plan covers migration of the **research findings and safety discipline** from RimDroid-NX2 v0.0.9 (`dotnet_runtime` Mono `289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7`) to the real transfer target, Unity Mono `c11bc9adba5d9dcad976d64b295bca8424fa41cd`. It does **not** treat modern .NET 9 Mono binaries, BCL assemblies, AOT objects, or build flags as Unity-compatible.

Research-only constraints remain in force:

- No original game or Unity files modified.
- No proprietary game binaries redistributed or supplied.
- No working NRO, CI artifact, branch, or game installation changed by this session.
- No bypass of licensing, ownership, executable-memory, publication, reader-lease, or fail-closed guards.
- Host execution and static audits are never reported as Switch 2 managed execution.

## Evidence labels

- **Static (v0.0.9):** `switch2/mono-v0.0.9` HEAD `7d33aebf1ca439b2fb532e4ba941d56aefd79604`.
- **Static (Unity):** checked-out Unity Mono commit `c11bc9adba5d9dcad976d64b295bca8424fa41cd`.
- **Executed locally:** only the proxy `Probe.dll` build/metadata parse described in `PROBE_METADATA_REPORT.md`.
- **User-reported hardware:** v0.0.9 reaches class lookup and returns `NULL`; managed invocation not reached.
- **Not available here:** Switch 2 device, kaiHEN runtime, devkitA64/libnx toolchain, CI artifact download, Unity Mono cross-build.

## Gate 0 — Do not migrate until v0.0.9 is explained

Unity work should remain planning-only until at least one of these is complete on an isolated v0.0.9 copy:

1. Exact CI `Probe.dll` is downloaded, hash-verified, and metadata-parsed.
2. Diagnostics from `TASK_15_RECOMMENDED_PATCHES.md` classify the failure as:
   - AOT name-cache short-circuit,
   - metadata/class-load error, or
   - wrong/stale assembly.
3. If class resolution succeeds, a genuine `mono_runtime_invoke()` of `Answer()` returns unboxed `42` with `exc == NULL`.

Reason: if the same callback path exists in Unity Mono (`mini-runtime.c:4551`, `class.c:3284-3297`, `aot-runtime.c:2850-2946`), migrating before understanding the failure would carry the same defect into the harder target.

## Gate 1 — Unity source inventory (static, completed here)

Confirmed in the Unity checkout:

| Concern | Unity location | Observation |
|---|---|---|
| Class lookup callback order | `mono/metadata/class.c:3255+`, `3284-3297` | `get_class_from_name` runs before normal name cache. |
| Checked lookup | `mono/metadata/class.c:3415`, `class-internals.h:1368` | `mono_class_from_name_checked` exists as internal API. |
| Public lookup error hiding | `mono/metadata/class.c:3443-3453` | Public API calls `mono_error_cleanup`. |
| AOT callback | `mono/mini/aot-runtime.c:2850-2946` | Returns `TRUE` with `klass=NULL` on cache miss; no observed `table_size == 0` guard. |
| No-AOT stub | `mono/mini/aot-runtime.c:6597-6602` | Returns `FALSE` when AOT is unavailable. |
| Callback install | `mono/mini/mini-runtime.c:4551` | Installs `mono_install_get_class_from_name(mono_aot_get_class_from_name)`. |
| AOT mode API | `mono/mini/driver.c:2324`, `3005`, `3026`, `3053` | `MONO_AOT_MODE_INTERP` and `INTERP_ONLY` exist. |
| Runtime init | `mono/mini/driver.c:2907`, `2937` | `mono_jit_init` / `mono_jit_init_version` exist. |
| Assembly open | `mono/metadata/domain.c:1100-1117` | `mono_domain_assembly_open` exists. |
| Invoke / unbox | `mono/metadata/object.c:3109`, `7414-7424` | `mono_runtime_invoke` and `mono_object_unbox` exist. |
| Interpreter bridges | `mono/mini/tramp-arm64.c:665-843`, `mono/mini/interp/interp.c:1490`, `2950` | ARM64 interp/native trampoline emitters and AOT lookups exist. |
| AOT trampoline emission | `mono/mini/aot-compiler.c:7716`, `7850-7854` | Emits/references interpreter bridge trampolines. |
| Error API | `mono/utils/mono-error.h:86-101` | Same public error helpers as needed for diagnostics. |
| Metadata decode API | `mono/metadata/image.h:79`, `mono/metadata/metadata.h:208-236` | Public table/string APIs exist. |
| Code manager guards | `mono/mini/mini-runtime.h:642`, `mono/utils/mono-codeman.c:132-686` | Uses `mono_codeman_disable_write`; no libnx publication backend observed. |
| Patch sites | `mono/mini/tramp-arm64.c:33-50`, `mono/mini/mini-arm64.c:1008`, `mono/mini/mini.c:2331` | Analogous to v0.0.9 guard sites but line offsets/APIs differ. |
| Build system | `configure.ac:1828-1935`, `4344`, `4711-4722`, `4900` | Autotools; arm64 target support; `--with-cross-offsets`; no Switch2 libnx target. |
| Corlib pin | `configure.ac:58-73` | Exact corlib/runtime interface GUID must be recorded for any Unity build. |

See `UNITY_MONO_MIGRATION_MATRIX.csv` for the full comparison.

## Gate 2 — Host Unity Mono validation (no device)

Purpose: reproduce the class-resolution diagnostic on Unity Mono itself, using a synthetic `Probe.dll`, before any cross-compilation.

Steps:

1. Work only in a fresh isolated clone/copy. Record `git rev-parse HEAD` and confirm `c11bc9adba5d9dcad976d64b295bca8424fa41cd`.
2. Inspect `./configure --help` before choosing flags. Require:
   - AOT compiler enabled;
   - interpreter enabled;
   - no `--enable-minimal=...,interpreter,...`;
   - no feature removal that hides the failure being investigated.
3. Build host Mono with recorded flags. Candidate shape (not executed in this session):

   ```bash
   set -euo pipefail
   git clone https://github.com/Unity-Technologies/mono.git unity-mono-host
   cd unity-mono-host
   git checkout c11bc9adba5d9dcad976d64b295bca8424fa41cd
   ./autogen.sh
   ./configure --help | tee configure-help.txt
   # Choose flags after reading configure-help.txt; record exact command in build-flags.txt.
   make -j"$(sysctl -n hw.ncpu)"
   ```

4. Build a Unity-profile `Probe.dll` from the same v0.0.9 `Probe.cs` source. Do not reuse the .NET 9 DLL.
5. Parse the Unity-built DLL with the same metadata parser. Assert:
   - assembly `Probe`;
   - TypeDef `0x020000002` = `RimDroidNX2.Probe`;
   - MethodDef `0x060000001` = `Answer`, `public static`, zero params, `I4` return.
6. Write a small host embedding test using Unity Mono APIs only:
   - `mono_jit_init_version(..., "v4.0.30319")` or `mono_jit_init`;
   - `mono_domain_assembly_open`;
   - the same checked-lookup, direct-token, method-signature, invoke, unbox, and exception-class diagnostics from `TASK_15_RECOMMENDED_PATCHES.md`.
7. Run the host test with AOT mode unset first, then with `MONO_AOT_MODE_INTERP` if supported by this build. Record both logs.

Host acceptance:

- host managed execution is labeled **host-only**;
- if host `mono_class_from_name()` works but the AOT-mode run fails, the AOT callback path is implicated;
- if host checked lookup reports an error, fix metadata/profile before any cross-build;
- no host result counts as Switch 2 evidence.

## Gate 3 — Unity AOT cross artifacts

Purpose: create Unity-profile AOT objects with independently checked symbols and relocations.

Steps:

1. Build or obtain a Unity Mono AOT cross-compiler for the chosen cross triple. Record:
   - compiler path, SHA-256, `--version`;
   - host and target triples;
   - `MONO_CORLIB_VERSION` from `configure.ac`;
   - cross offsets file if `--with-cross-offsets` is used (`configure.ac:4344`).
2. AOT-compile only synthetic/allowlisted assemblies initially:
   - Unity corlib;
   - the Unity-profile `System` / runtime facade actually required by the build;
   - Unity-profile `Probe.dll`.
3. Use the interpreter AOT form that corresponds to Unity's `MONO_AOT_MODE_INTERP` support. Do not assume v0.0.9's exact `--aot=interp,static,...` string is valid; record the exact compiler output and flags.
4. For each object, record:
   - ELF machine/type;
   - section flags and rejection of any `W+X`;
   - relocations;
   - global symbols, especially `mono_aot_module_*_info`;
   - `interp_to_native_trampoline` and `native_to_interp_trampoline` in corlib;
   - trampoline pool sizes, including empty pools, so emptiness is not mistaken for coverage.
5. Generate a fresh registration header from actual symbols. Do not hand-write addresses.
6. Produce a fresh audit CSV for Unity artifacts. Do not reuse `AOT_TRAMPOLINE_COVERAGE.csv` from the .NET 9 build as proof.

Stop conditions:

- missing `mono_aot_module_Probe_info`;
- missing interpreter bridge symbols;
- `W+X` section;
- `TEXTREL` in final ELF later;
- AOT compiler/runtime version mismatch;
- corlib/runtime GUID mismatch.

## Gate 4 — Switch2 runtime port (isolated source copy only)

Port the **safety model**, not v0.0.9 object code.

Required work items:

1. **Publication allocator**
   - Port exact-range one-shot publication from v0.0.9 `allocator.c` to Unity's code-manager model.
   - Keep reader leases, owner checks, close checks, and unsized-flush abort.
   - Add sized publish through the Unity equivalent of `mono_codeman_disable_write` / `MINI_END_CODEGEN` (`mono/mini/mini-runtime.h:642`).
   - Refuse `size <= 0`; refuse republish/overlap; log every blocked path.
2. **Fail-closed patch sites**
   - Re-derive guards in Unity `mono/mini/tramp-arm64.c` (`mono_arch_patch_callsite`, `mono_arch_patch_jump_trampoline`, `mono_arch_patch_plt_entry`), `mono/mini/mini-arm64.c` (`mono_arch_patch_code_new`, breakpoints), `mono/mini/mini.c`, and `mono/utils/mono-codeman.c`.
   - Do not lift a guard to make a path pass.
3. **Static-only bring-up**
   - Set AOT/interp mode before registration.
   - Register only the audited Unity AOT modules.
   - Keep a staged `managed_ready`/`static_only` gate; report exact blocked reason.
4. **Configuration**
   - Create a separate package directory with Unity BCL paths and Unity-required config.
   - Do not reuse `assembly_dir = "lib_net9.0;framework_net9.0"` or `icudt77l.dat` unless the Unity build specifically requires and verifies them.
5. **Zero table-size safety**
   - Unity's `mono_aot_get_class_from_name()` lacks the dotnet runtime's observed `table_size == 0` guard before modulus.
   - Add a defensive check in the isolated diagnostic build: if `table_size == 0`, return `FALSE` so normal metadata lookup can proceed. This is a defensive AOT callback fix, not an executable-memory guard bypass.
   - Keep a log line for this case.

## Gate 5 — Staged on-device experiment

Only after Gates 0-4 pass. Use a fresh homebrew process for each attempt.

Recommended stage log sequence:

```text
1. Build/runtime identity + SHA-256 manifest
2. SDK JIT backend preflight (staging alias expected), then close preflight mapping
3. Dependency presence check (not load)
4. Set AOT/interp mode
5. Register static AOT modules
6. Arm static-only guard; no dynamic executable allocation/publication/mutation
7. application_initialize / Unity config parse
8. mono_jit_init_version or mono_jit_init
9. Log domain, runtime build info, callback/mode state
10. mono_domain_assembly_open("Probe.dll")
11. Log image name/filename/assembly name
12. Decode TypeDef rows; log token 0x020000002 if present
13. mono_class_from_name_checked + MonoError log
14. public mono_class_from_name comparison
15. direct token lookup if needed (diagnostic only)
16. method token/flags/signature check
17. mono_runtime_invoke(m, NULL, NULL, &exc)
18. exception-class log if exc; otherwise mono_object_unbox and compare 42
19. mono_jit_cleanup; application_terminate; fresh process before relaunch
```

Device pass criteria:

- all expected stage lines present;
- no guard abort or unexpected JIT backend;
- real image and metadata identity confirmed;
- method signature is static `Int32 Answer()`;
- `exc == NULL`;
- unboxed value equals `42`;
- `GENUINE MANAGED INVOCATION PASS` line emitted.

Device stop criteria:

- class lookup fails again with no metadata row — stop, do not guess;
- checked lookup has `MonoError` — fix profile/dependency, do not bypass;
- direct token lookup also fails — stop;
- any dynamic codegen/publication/live patch is requested — fail closed and record the path;
- unexpected thread/signal behavior or hang — stop and use a fresh process.

## Gate 6 — RimWorld / Unity 2022.3 integration direction

This is long-term planning, not part of the Probe proof.

Relevant existing research source in RimDroid-NX2 v0.0.9:

- `unity/src/main/cpp/il2mono/api_init.c:507+` shows the Android/il2mono init shape:
  - `il2mono_load_mono()`;
  - config load;
  - `mono_set_dirs()`;
  - `mono_config_parse(NULL)`;
  - logging handlers;
  - `mono_jit_init_version(domain, "v4.0.30319")`.
- `il2mono.h` documents the handle model (`Il2CppClass*` as `MonoClass*`, `MethodInfo*` as `MonoMethod*`).

Migration principles:

- Keep Switch2 adaptation in a separate loader/runtime layer.
- Do not modify game assemblies or data.
- Do not claim IL2CPP compatibility from the Probe experiment alone.
- Re-audit the full il2mono API surface against Unity Mono `c11bc9ad` before attempting game execution.
- Preserve legal ownership and licensing checks; no bypass is acceptable.

## Acceptance summary

A Unity Mono migration is credible only when all of the following are true:

1. v0.0.9 class-resolution failure is explained and a genuine `Answer() == 42` invoke is reproduced, or its root cause is demonstrably isolated.
2. Unity host diagnostics reproduce the checked/token behavior with a Unity-profile `Probe.dll`.
3. Unity AOT cross artifacts are independently audited (hash, ELF, relocations, trampolines, registration symbols).
4. Unity Switch2 guards are ported to Unity source paths and remain fail-closed.
5. Device logs show genuine `mono_runtime_invoke()` success with no guard violations.
6. No original game/Unity file was modified and no proprietary binary was redistributed.

## Current blockers

- No Switch 2 hardware or devkit toolchain in this session.
- Exact v0.0.9 CI artifact unavailable (GitHub artifact download requires authentication).
- No Unity Mono cross-build performed here.
- No Unity-profile `Probe.dll` built or parsed here.
- No on-device managed execution observed by this assistant.
