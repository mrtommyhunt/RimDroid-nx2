# TASK 13 — Mono interpreter integration (research)

## Scope / constraints
- **Research only. No original game files modified; no proprietary binaries redistributed; no unlicensed code copied.** No safety checks bypassed.
- Goal: identify smallest safe route to **genuine C# execution** on Switch 2 for the modern Mono line (289cdaa context), as groundwork toward RimWorld 1.6.4633 native (Unity Mono `c11bc9adba5d9dcad976d64b295bca8424fa41cd` remains separate compatibility target).
- Evidence basis: static source audit of `exelix11/dotnet_runtime` commit `289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7` plus public `kaihen`/`libounce` source clones in `/private/var/folders/qj/6m0ffjgx2453ldctvlhncjjc0000gn/T/opencode/research/`.
- User context (not re-executed): cross-core executable publication is hardware-verified; v0.0.6 fully source-built Mono NRO passed hardware preflight and all dependency checks; managed execution intentionally blocked.

## Evidence labels
- **Static (289cdaa):** code read in dotnet_runtime checkout.
- **Static (kaihen/libounce):** code read in public clones.
- **Inference:** design recommendation from static evidence.

## 1) Exact Mono execution entry points (Static)

### Embedding/runtime init
- `src/mono/mono/mini/driver.c:2734-2745` `mono_jit_init_version()` -> `mini_init()`.
- `src/mono/mono/mini/mini-runtime.c:4639+` `mini_init()`:
  - `mono_interp_stub_init()`, then if interpreter enabled `mono_ee_interp_init(...)` (`~4670-4672`).
  - `mini_jit_init()` (`mini.c:4350+`) / `mini_jit_init_job_control()`.
  - creates codeman (`mono_code_manager_new*`), installs callbacks: `runtime_invoke=mono_jit_runtime_invoke`, `compile_method`, `create_jit_trampoline`, `free_method`, etc (`~4720-4755`).
  - `mono_arch_init()`; registers icalls/trampolines; `mono_runtime_init_checked()` (`~4910`), attaches current thread, startup hooks.
- `src/mono/mono/mini/interp/interp.c:8937+` `mono_ee_interp_init()` registers interp callbacks (`mini_install_interp_callbacks(&mono_interp_callbacks)`), transform init, tiering setup.

### Managed method execution entry points
- External/embed API: `src/mono/mono/metadata/object.c` `mono_runtime_invoke()` -> `mono_runtime_invoke_checked()` / `do_runtime_invoke()` -> installed `callbacks.runtime_invoke` (mini-runtime sets to `mono_jit_runtime_invoke`).
- JIT/runtime invoke bridge: `src/mono/mono/mini/mini-runtime.c:3474+` `mono_jit_runtime_invoke()`.
  - if `mono_ee_features.force_use_interpreter` => `mini_get_interp_callbacks()->runtime_invoke(...)` (interpreter path).
  - else may compile/lookup runtime-invoke info and call compiled invoke; may fallback to interp in specific cases.
- Interpreter invoke: `src/mono/mono/mini/interp/interp.c:2178-2235` `interp_runtime_invoke()` obtains runtime invoke wrapper, builds interp frame, calls `mono_interp_exec_method()`; returns stack result.
- Interpreter method pointer/entry:
  - `interp_create_method_pointer()` (`interp.c:3412+`) returns native-callable address/ftndesc; can use static entry funcs table, or `interp_entry_from_trampoline` and may compile lmf wrapper via `mono_jit_compile_method_jit_only(...)` (`~3532`).
  - `interp_entry_from_trampoline()` (`interp.c:3147+/3257+`, ARM64 has `MONO_ARCH_HAVE_INTERP_ENTRY_TRAMPOLINE=1` in `mini-arm64.h`) copies native call context -> interp frame and calls `interp_exec_method`.
  - `get_interp_to_native_trampoline()` (`interp.c:1687-1710`) selects AOT trampoline (`mono_aot_get_trampoline("interp_to_native_trampoline")`) or arch-generated trampoline (`mono_arch_get_interp_to_native_trampoline()`), caches it.
- ARM64 trampoline emitters (executable code): `src/mono/mono/mini/tramp-arm64.c`
  - `mono_arch_create_generic_trampoline` (~119+), `mono_arch_create_specific_trampoline` (~340+), unbox/rgctx/virtual/SDB trampolines.
  - `mono_arch_get_interp_to_native_trampoline` (700-829) and `mono_arch_get_native_to_interp_trampoline` (829-915+).
- **Critical for "dynamic trampolines" route:** these emit code via `mono_global_codeman_reserve` + `MINI_BEGIN/END_CODEGEN*` and some paths patch (`mono_arch_patch_callsite`, jump trampoline patch).

## 2) Thread-local cache synchronization (Static / Inference)

### What exists
- ARM64 code flush primitive: `src/mono/mono/mini/mini-arm64.c:2670-2705` `mono_arch_flush_icache()` performs `dc civac` per dcache line, `dsb ish`, `ic ivau` per icache line, `dsb ish`, `isb` (non-Apple path). Apple uses `sys_icache_invalidate`.
- libnx codeman currently does only D-cache flush on RW/RX aliases (`src/mono/mono/utils/mono-codeman-libnx.c:132-140`); no icache invalidate, no kaiHEN publish-range API.
- libounce alias JIT: `jitTransitionToExecutable()` publishes alias then `armICacheInvalidate(rx,size)` (`libounce/nx/source/kernel/jit.c:191-235`).
- kaiHEN provider: `kaihenJitPublishRanges()` validates/merges ranges, sends RO publish command, then local `armICacheInvalidate()` per merged range (`kaihen/libkaihen/source/jit.c`).
- kaiHEN RO authoritative publish: `roPublishCode()` does per-word `dc cvau`, `dsb ish`, `ic ivau`, `dsb ish; isb` (`kaihen/ro/source/process_memory.cpp`).

### Gaps / requirement
- **Writer-side invalidation exists, but runtime pointer publication discipline is not Switch2-safe by default.** Generated code can become reachable through cached function pointers/trampoline tables before/without a single explicit publish transaction.
- Required safe pattern (Inference): write into RW staging -> exact-range publish (kaiHEN/RO) -> architecture barrier/IC invalidate as required by platform contract -> release-store pointer/table entry -> readers acquire-load pointer before call. No mutation after publish.
- For Mono integration, publication must happen at a choke point (codeman/codegen end / trampoline install) before storing callable pointers into global/runtime-visible locations.

## 3) Precompiled ARM64 trampolines (preferred investigation)

### Existing AOT/trampoline loading support (Static)
- `src/mono/mono/mini/aot-runtime.c` already supports loading trampolines from AOT image:
  - `mono_aot_get_trampoline_full(name, &tinfo)` / `mono_aot_get_trampoline(name)` (`~5730-5755`) loads from mscorlib AOT module and registers unwind info.
  - `mono_aot_create_specific_trampoline()` (`~6000-6125`) uses prebuilt page trampolines (`USE_PAGE_TRAMPOLINES`) or numerous trampolines from AOT GOT slots; can load `specific_trampolines_page*` / `rgctx_trampolines_page*` and uses `mono_aot_get_trampoline(mono_get_generic_trampoline_name(tramp_type))` for generic trampoline addresses.
  - `load_function_full()` resolves patch info/GOT slots for trampolines from AOT blob.
- Interpreter AOT hook exists: `get_interp_to_native_trampoline()` uses `mono_aot_get_trampoline("interp_to_native_trampoline")` when `mono_use_aot` (`interp.c:1687-1704`).
- AOT compiler emits ARM64 trampoline pages (`src/mono/mono/mini/aot-compiler.c` ARM64 section around `arm64_emit_specific_trampoline_pages` / `tramp_page_*` symbols; emits `specific_trampolines_page`, `rgctx_trampolines_page`, offsets etc.).
- AOT runtime has mode flags: `mono_aot_only`, `mono_llvm_only`, `mono_use_interpreter`, `mono_ee_features.use_aot_trampolines` (`mini-runtime.c`, aot-runtime.c paths).

### What precompiled route can eliminate (Inference)
- **Can likely eliminate runtime *generation* of selected trampolines** (generic/specific/rgctx/IMT/vtable thunk pages) by loading AOT-provided trampolines/pages and forbidding dynamic creation.
- **Harder to eliminate entirely:** code-manager bookkeeping, writable GOT/data relocation pages, and any code paths that still patch executable bytes. Also some runtime features still allocate executable memory.

### Practical precompiled route for Switch 2 (smallest-safe)
1. Build a tiny AOT image that contains trampoline metadata/pages for ARM64 (`interp_to_native_trampoline`, generic trampolines, specific/rgctx trampoline pages) using AOT compiler.
2. At runtime force interpreter + AOT trampoline use; on Switch2 staged backend, deny dynamic trampoline emission (`mono_arch_create_*_trampoline` / codeman reserve for executable code after init) and fail closed.
3. Pre-map/publish trampoline pages read-only/executable through kaiHEN-safe publication path once at image load (no post-publish mutation).
4. Replace mutable jump-slot patching with writable data indirection only (GOT/data page in RW memory), never patch RX instructions.
5. Keep managed method bodies interpreted (`interp_runtime_invoke` path) so no method JIT codegen.

## 4) AOT compiler configuration and build commands (Static source clues + recommended commands)

### Source clues
- AOT options parsed in `src/mono/mono/mini/aot-compiler.c` (`mono_aot_parse_options`, option strings include `interp`, `trampolines=`, `rgctx-trampolines=`, `nimt-trampolines=`, `nftnptr-arg-trampolines=`, `ngsharedvt-arg-trampolines=`, `trampolines-page-size=`, `static`, `full`, `llvmonly`, etc.).
- ARM64 AOT compiler emits trampoline pages (`specific_trampolines_page`, `rgctx_trampolines_page`) and records trampoline counts/offsets.
- `mini-runtime.c` supports `--aot`, `--aot-path`, `--full-aot`, `--hybrid-aot`, `--interp`, `--full-aot-interp` combinations (option table in driver/runtime; static clue).

### Recommended build commands (not executed)
*Host-side, for isolated test assembly / trampoline-bearing corlib image; adjust toolchain/paths for Switch2 target build system.*

```sh
# Build Mono (host tools) - example only, depends on local mono build setup
# From dotnet_runtime/src/mono
# ./autogen.sh --host=aarch64-... or use existing Switch2 cross build used for v0.0.6

# AOT-compile a tiny managed test assembly (interpreter-friendly metadata preserved)
mono --aot=full,interp,mtriple=aarch64-linux-gnu,static=false,trampolines=4096,rgctx-trampolines=4096,nimt-trampolines=512 ./TinyTest.dll

# Optional: AOT-compile corelib/framework subset if runtime expects AOT trampoline symbols there
mono --aot=full,interp,mtriple=aarch64-linux-gnu,trampolines=8192,rgctx-trampolines=8192,nimt-trampolines=1024 ./System.Private.CoreLib.dll
```

**Inference:** for Switch2, prefer `interp`+AOT trampolines (no method code JIT) over `fullaot` method compilation; the exact winning flag set must be validated against this fork's option parser and target triple/toolchain.

## 5) Compatibility with Unity's Mono fork (`c11bc9...`)

- **Unity fork (RimWorld 1.6.4633 target):** Unity 2022.3.35f1 uses Unity Mono fork commit `c11bc9adba5d9dcad976d64b295bca8424fa41cd` (Task 10 context). RimDroid README states Native ARM64 Mono switch uses Unity Mono fork for RimWorld 1.6.
- **This audit target:** modern dotnet/runtime Mono line at `289cdaa5...` (libnx codeman path present) — different runtime generation, build system, BCL/layout assumptions, and embedding behavior.
- **Compatibility assessment (Inference):**
  - **ABI/symbol-level:** not drop-in compatible with Unity-embedded il2mono shim expectations.
  - **Behavior-level:** interpreter/trampoline concepts transfer, but APIs/options/metadata/BCL packaging differ.
  - **Best use:** de-risk Switch2 executable publication + trampoline publication model on modern Mono first (already close). Then port the same publication/synchronization discipline to Unity Mono fork or provide adapter layer for RimWorld.

## 6) Dynamic vs precompiled trampolines (comparison)

| Aspect | Dynamic trampolines (current path) | Precompiled trampolines (AOT-loaded) |
|---|---|---|
| Executable memory | Needs runtime RW->publish RX for trampolines; hardware publish verified by user context but integration risky | Trampoline bytes can be prebuilt and published once at load; potentially minimal/no runtime codegen |
| Sync complexity | High: every emitted/patched trampoline needs exact-range publish + pointer publication ordering + no-live-patch discipline | Lower at runtime: mostly load-time publish + immutable RX + RW data/GOT indirection |
| Mono modifications | Codeman publish backend, disable live patching, init ordering/threading constraints | AOT image loading/selection, ensure `aot_get_trampoline` paths used, disable dynamic fallback, still need codeman/pointer discipline |
| Compatibility with 289cdaa | Closer to existing code, but conflicts with in-place patching and libnx codeman assumptions | Supported partially by existing AOT trampoline infrastructure; needs careful mode selection |
| Priority for first genuine C# | High (shortest path if patch sites fenced) | High (cleaner/smaller steady-state; may avoid most runtime code emission) |

## 7) Smallest safe route to genuine C# execution (recommended)

**Recommended order (Inference, safety-first):**

1. **Stay on interpreter-only managed execution** (`force_use_interpreter` / `--interp` equivalent) so no method-body JIT. Entry path target: `mono_runtime_invoke` -> `mono_jit_runtime_invoke` -> `interp_runtime_invoke` -> `mono_interp_exec_method`.
2. **Precompile/load trampolines from AOT image where possible** (especially `interp_to_native_trampoline` and generic/specific trampoline pages). Force `mono_use_aot` + `use_aot_trampolines` path for trampoline lookup; fail closed if dynamic trampoline generation requested.
3. **Make dynamic executable publication impossible after startup**: Switch2 codeman backend uses kaiHEN exact-range publish for one-shot code ranges; reject `JitType_CodeMemory` RWX alias assumptions and reject in-place patch APIs (`mono_arch_patch_callsite`, `mono_arch_patch_jump_trampoline`, `mono_arch_patch_code_new`).
4. **Keep cross-core safety explicit:** publish ranges, then release-store entry pointers; remote execution only after publish completes. Single-threaded bring-up first (no tiered/finalizer stress beyond minimum; or keep but no codegen).
5. **Minimal managed payload:** tiny assembly with `static int M()=>42`, netstandard2.0/net9-compatible as selected by target runtime; preload only required BCL (`System.Private.CoreLib.dll` + minimal config). Run on one thread, print result, exit.

**Why this is smallest/safest:** uses already-verified hardware publication primitive (user context) but minimizes number of runtime-generated executable artifacts and avoids live RX patching.

## 8) Concrete code touchpoints for integration (Static)

- `src/mono/mono/utils/mono-codeman-libnx.c`: replace `jitCreate`/`JitType_CodeMemory`-only + dcache flush with kaiHEN staged publish-range backend; add lifecycle/state.
- `src/mono/mono/mini/mini-runtime.c`: Switch2-safe mode gates (force interp, disable tiered/AOT-mixed codegen, prepublish trampolines, fail closed on runtime codegen).
- `src/mono/mono/mini/interp/interp.c`: prefer `mono_aot_get_trampoline("interp_to_native_trampoline")` path; avoid runtime-generated entry trampolines / precreate and publish once.
- `src/mono/mono/mini/tramp-arm64.c`: gate out `mono_arch_patch_callsite/patch_jump_trampoline` and runtime trampoline emitters on Switch2 staged mode after startup.
- `src/mono/mono/mini/mini-arm64.c`: route `mono_arch_flush_icache`/`patch_code_new` through publish abstraction or fail closed.
- `src/mono/mono/mini/aot-compiler.c` + `aot-runtime.c`: ensure required trampoline symbols/pages are emitted and loadable for arm64 (`specific_trampolines_page`, `rgctx_trampolines_page`, `interp_to_native_trampoline`).

## 9) Blockers / unknowns

- No on-device execution performed in this session; integration claims remain static until hardware run.
- 289cdaa codeman has no kaiHEN publish-range integration; live-patch sites remain.
- AOT trampoline coverage for *all* needed interpreter entrypoints in this fork/config is unproven (especially native-to-interp/ftndesc paths).
- Unity Mono `c11bc9` compatibility is still required for final RimWorld 1.6 path; modern Mono results are groundwork only.
- Managed BCL minimal set and packaging for first `42` test still need on-target validation.

## Deliverable
- This file: `TASK_13_MONO_INTERPRETER_INTEGRATION.md`
