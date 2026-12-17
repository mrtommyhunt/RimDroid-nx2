# Task 17 — Unity Mono `c11bc9ad` First Build Plan (source-audited)

## Evidence label
- **Static source audit** of Unity Mono `c11bc9adba5d9dcad976d64b295bca8424fa41cd` (local clone).
- **No local cross-build executed** (missing devkitA64/libnx toolchain).

## Source inspected
- `/private/var/folders/qj/6m0ffjgx2453ldctvlhncjjc0000gn/T/opencode/research/unity-mono-c11bc9ad`
- Key files: `unity/unity_config.h`, `unity/libnx2/libnx2_thread_info.h/c`, `unity/libnx2/libnx2_mono_support.c`, `unity/unity_utils.c`, `mono/utils/mono-threads-posix.c`, `mono/utils/mono-os-mutex.h`, `mono/utils/mono-codeman.c`, `mono/mini/aot-compiler.c`.

## Existing Unity libnx2 observations
- `unity/libnx2/` already contains thread-info stubs and Mono support helpers (`mono_nx2_set_config_args`, `mono_nx2_initialize_port`).
- `unity_config.h` defines `PLATFORM_LIBNX2` clock/file mapping and includes `libnx2_mono_support.h` for libnx2.
- `libnx2_mono_support.c` provides `clock_gettime` shim and config arg injection.
- `libnx2_thread_info.c` is currently stubby (`mono_threads_platform_yield` null, stack bounds hardcoded to 2MB, no real thread registration/yield/suspend details visible).

## Highest-risk porting areas (must handle before claiming build)

1. **No JIT / no executable memory (Switch 2 policy)**
   - Reuse v0.0.11 invariant: no RWX, no exec mprotect, no live code patching.
   - `mono-codeman.c` already has `HOST_LIBNX`-specific support for external codeman and `nx_publisher_publish/flush/icache` hooks; Unity Mono will need the same audited publisher API used by v0.0.11 allocator.
   - `aot-compiler.c` contains `HOST_LIBNX` emission behavior; inspect for name-table omission and trampoline assumptions.

2. **Threading / TLS / stack bounds**
   - `libnx2_thread_info.c` has TODOs/stub behavior (`stack_start_limit = 2MB`, yield no-op). Needs real libnx2 thread APIs (stack bounds, current thread, yield/sleep, thread IDs).
   - `mono-threads-posix.c` in Unity Mono differs from .NET 9; must audit for memory barrier process-wide mprotect (GC crash analogue) and HOST_LIBNX thread detach/join semantics.

3. **Signals/safepoints**
   - Unity Mono supports hybrid suspend; Switch/libnx may lack POSIX signals used by suspend. Prefer cooperative/hybrid-safe configuration and verify `mono_threads_suspend` backend.

4. **File I/O / icalls**
   - Unity embedding expects platform file/path services. `unity_utils.c` and config args (`mono_nx2_*`) must map to sdmc paths and read-only game data layout.

5. **AOT-only/interpreter-only mode selection**
   - Need explicit runtime mode for Switch 2: full AOT or interp-only/AOT-interp hybrid depending on what Unity 2022.3.35f1 expects. Unity Mono historically uses hybrid/AOT with interpreter fallback in some configs; this must be validated against RimWorld assemblies.

## First files/functions to modify (planned)

1. `builds/libnx2/Makefile` / build scripts (create if missing for v2 target): toolchain flags, devkitA64, libnx2/libounce includes, `-DPLATFORM_LIBNX2 -DHOST_LIBNX` as appropriate.
2. `unity/libnx2/libnx2_thread_info.c`
   - implement `mono_threads_platform_yield()`
   - implement correct stack bounds/current thread (`pthread`/libnx thread APIs)
   - add register-thread/unregister hooks if needed.
3. `unity/libnx2/libnx2_mono_support.c`
   - sdmc path mapping, config dirs, I/O helpers used by Unity config.
   - logging bridge (`rd_nx_stage` equivalent).
4. `unity/unity_config.h`
   - ensure `PLATFORM_LIBNX2` selects correct headers and no desktop-only assumptions.
5. `mono/utils/mono-threads-posix.c` / `mono-threads.h` (Unity fork)
   - port memory-barrier-process-wide workaround used in .NET 9 libnx path carefully (no exec mprotect).
6. `mono/utils/mono-codeman.c` + new `mono-codeman-libnx2.c` shim
   - wire external codeman/publisher for static-only publication.
7. `mono/mini/aot-runtime.c` / `aot-compiler.c`
   - fail-closed/fallback for class-name table omission (same root cause class).
8. `eglib`/buildsystem files only as required by libnx2 toolchain.

## Suggested patch strategy
- Keep patches as small, auditable `.patch` files in `task17_artifacts/unity_mono_patches/`.
- Start with compile-only target: static `libmonosgen-2.0`/Unity mono runtime objects for arm64 libnx2.
- Do not integrate UnityPlayer until runtime init + managed smoke test passes under same invariants.

## Exact build commands (to run on devkitA64 machine/CI)
```bash
# prerequisites: DEVKITPRO=/opt/devkitpro, libnx2/libounce headers/libs available
cd /path/to/unity-mono-c11bc9ad
# inspect existing build entrypoints
ls builds
# expected path (if present/created):
make -C builds/libnx2 -j$(nproc)
# or cmake/autotools variant depending on upstream build scripts; record actual command used.
```

## Blockers
- No devkitA64/libnx2 toolchain in local environment.
- Unity Mono fork has partial libnx2 stubs; needs real Switch 2 thread/memory/platform integration.
- Compatibility with Unity 2022.3.35f1 player ABI must be validated before runtime integration.
