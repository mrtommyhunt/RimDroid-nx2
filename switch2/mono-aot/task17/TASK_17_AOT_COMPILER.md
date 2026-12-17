# Task 17 — AOT Compiler Investigation / Closure Plan

## Evidence label
- **GitHub Actions metadata**: inspected via GitHub API (local execution of `curl`/`python`).
- **Static analysis**: local workflow/source inspection.
- **No local cross-compiler build**: devkitA64/libnx/llvm-ar toolchain not present on this machine.

## Latest v0.0.11 runs (GitHub API)
Branch `switch2/mono-v0.0.11`:
- `50096445535` sha `626ec51f` — **failure** — "Switch 2 Mono managed compatibility and name-table diagnostics"
- `50095840974` sha `b881c4aa` — failure
- `50095300453` sha `a7c83512` — failure

Latest run job details (`50096445535`):
- `source-cross-compiler-audit` — failure at step **Build instrumented source AOT cross-compiler**
- `source-runtime-nro` — success

Conclusion: the runtime packaging path succeeded, but the instrumented source AOT cross-compiler build is still failing in CI. The run logs artifact could not be downloaded anonymously (`/logs` endpoint returned non-zip/404 in this environment), so the exact compiler error line was not captured locally.

## What v0.0.11 was trying to do
Workflow: `.github/workflows/switch2-mono-aot.yml`.
- Builds host managed Probe/Stress and runs host check.
- Rebuilds source libnx runtime.
- Builds AOT cross compiler via `llvm-ar`/CMake target `mono-sgen` (`build_compiler.sh`).
- Runs `compiler_audit.sh` and `aot_compile.sh`.
- `patch_compiler.py` patches a separate AOT cross build to bypass MonoError for `class_from_typeref_checked` during AOT class name lookup (experiment only).

## Static diagnosis from sources

### Runtime-side root cause (confirmed by Task 16, still relevant)
Pinned .NET 9 AOT emitter `src/mono/mono/mini/aot-compiler.c` `emit_class_name_table()`:
- takes `MonoError *error`
- gets token, computes hash
- does `klass = mono_class_get_checked(image, token, error)` / handles typedef/typeref
- on failure: `mono_error_cleanup(error); continue;` **silently skips row**
- no row written to `mono_aot_class_name_table` for that class.

Unity Mono `c11bc9ad` has the same pattern (`if (!klass) { mono_error_cleanup(error); continue; }`).

### Compiler wrapper experiment in v0.0.11
`patch_compiler.py` replaces:
```c
klass = mono_class_get_checked (image, token, error);
```
with:
```c
klass = class_from_typeref_checked (image, token, error); /* patched: skip MonoError failure */
```
inside `emit_class_name_table` only. This is not a real fix; it narrows behavior for TypeRef path and does not address the root silent-skip policy.

## Why compiler-side closure is still open
- CI cannot currently produce the instrumented compiler artifact because the cross-compiler build step fails.
- Even if build succeeds, the real fix must not silently omit rows. It must either emit a valid row or fail closed with a visible error.
- Direct token fallback in runtime (`probe_runtime.inc`) is diagnostic only and bypasses name table; not production.

## Production-safe fix options

### Option A (preferred for .NET 9 experimental line): fail closed in AOT compiler
In `emit_class_name_table()`:
- if `mono_class_get_checked` fails, log image/token/error and `return FALSE` / set AOT failure (do not `continue`).
- same for name retrieval failures.
- This forces broken emission to fail at build time instead of producing a silently incomplete name table.

### Option B (narrow metadata-source fallback, still compiler-side)
For TypeDef rows where class loading fails due to non-layout-critical issue, emit name from metadata tables directly (namespace/name strings from TypeDef row) instead of `mono_class_get_checked`. Must be limited to metadata name emission and must not fabricate method/runtime state.

### Option C (Unity Mono parity later)
Apply same fail-closed/fallback policy to Unity Mono `c11bc9ad` after .NET 9 line is green.

## Recommended next commands (CI/dev machine with toolchain)
```bash
# in Actions or devkit container
cd switch2/mono-aot
./build_compiler.sh
./compiler_audit.sh
./aot_compile.sh
python3 audit_aot.py aot-output/Probe.dll.o
```
Capture failing compiler log lines and `MonoError` contents from instrumented compiler.

## Decision
- Keep `name_table.py` metadata repair as **diagnostic artifact only**.
- Do **not** claim AOT compiler root cause closed until CI compiler build passes and compiler emits correct Probe/Stress name-table rows without post-hoc repair.
