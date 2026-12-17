# Task 17 — Experiment Results

## Evidence labels used
- **Static analysis**: source inspection only.
- **Local execution**: command executed on this macOS host.
- **Cross-compilation/build attempt**: attempted or intentionally not run; toolchain constraints noted.
- **Switch 2 hardware execution**: none by assistant.

## Environment / constraints (local execution)
- Date: 2026-12-17 (host).
- Host: macOS arm64 (`Darwin`), workspace not a git repo.
- Available: `python3`, `dotnet` (SDK present but runtime launch for Host.csproj failed due missing local runtime config in that context), `clang`, `curl`, `rg`.
- Missing: `gh`, `readelf`, `llvm-readelf`, `monodis`, `ilspycmd`, devkitA64/libnx toolchain (`aarch64-none-elf-gcc`, `DEVKITPRO` unset).

## Source / revisions (local execution)
- Downloaded v0.0.11 source inspected: `/Users/tommyhunt/Downloads/RimDroid-nx2-switch2-mono-v0.0.11` (not git repo).
- GitHub v0.0.11 source cloned for isolated work: `/private/var/folders/qj/6m0ffjgx2453ldctvlhncjjc0000gn/T/opencode/research/RimDroid-nx2-v0.0.11-git`, branch `switch2/mono-v0.0.11`, local branch `task17-local-experiment`, HEAD `626ec51f31c80f248c6e9689a8b274c5047be3c5`.
- Pinned .NET 9 Mono runtime source: `/private/var/folders/qj/6m0ffjgx2453ldctvlhncjjc0000gn/T/opencode/research/dotnet_runtime`, HEAD `289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7` (`exelix11/dotnet_runtime`).
- Unity Mono source: `/private/var/folders/qj/6m0ffjgx2453ldctvlhncjjc0000gn/T/opencode/research/unity-mono-c11bc9ad`, HEAD `c11bc9adba5d9dcad976d64b295bca8424fa41cd` (`Unity-Technologies/mono`).

## Experiments

### E1 — v0.0.11 GC guard path audit (static analysis)
- Inspected `switch2/mono-aot/source_rebuild.sh`, `allocator.c`, `main.c`, `stress/Stress.cs`.
- Inspected pinned .NET 9 runtime `mono-mmap-libnx.c`, `mono-threads-posix.c`, `sgen-mono.c`, `mini-exceptions.c`, `hazard-pointer.c`.
- Result: identified overbroad `mono_mprotect` guard as cause of `BLOCKED: protection change outside fake heap` during GC STW memory barrier.
- Status: **Root cause identified (high confidence, static).**

### E2 — Threading path audit (static analysis)
- Inspected `Stress.Threading()` (uses `System.Threading.Thread.Start/Join`), runtime init/invoke path, cross-thread native fixture.
- Result: crash window overlaps delegate/generic trampoline + thread startup; final crash site unproven. Existing guards block live callsite/jump/plt/thunk patching.
- Status: **Partially diagnosed; needs hardware log/backtrace.**

### E3 — GitHub Actions v0.0.11 status (local execution via API)
- Command: `curl https://api.github.com/repos/mrtommyhunt/RimDroid-nx2/actions/runs?branch=switch2/mono-v0.0.11...`
- Result: latest runs failed (50096445535/50095840974/50095300453). Job detail for 50096445535: `source-cross-compiler-audit` failed at `Build instrumented source AOT cross-compiler`; `source-runtime-nro` succeeded.
- Log download: API logs endpoint did not provide downloadable zip in this environment.
- Status: **Compiler CI still failing; exact compiler stderr not captured.**

### E4 — Managed stress fixture build (local execution)
- Command: `dotnet build switch2/mono-aot/stress/Stress.csproj -c Release`
- Result: **PASS** (`Stress.dll` built).
- Command: `python3 -m py_compile ...` for AOT scripts.
- Result: **PASS**.
- Command: `cc -shared -fPIC switch2/mono-aot/stress/native.c -o /private/var/folders/.../rd-stress.so`
- Result: **PASS** (after using approved temp path; initial `/tmp/opencode` path failed because missing dir).
- Command: `dotnet run --project switch2/mono-aot/host/Host.csproj -c Release`
- Result: **FAIL** on this host (`Microsoft.NETCore.App 9.0.0` runtime launch failure in this environment context). Not a code compilation failure.

### E5 — Unity Mono source audit (static analysis)
- Inspected Unity Mono `c11bc9ad` `unity/libnx2/*`, `unity/unity_config.h`, `mono/utils/mono-threads-posix.c`.
- Result: libnx2 thread-info is stubbed (yield no-op, hardcoded 2MB stack bounds); memory barrier uses `mono_mprotect` RW/NONE page toggles (same risk class as .NET 9). No existing `builds/libnx2` directory found (only `versions-win64.txt` in builds).
- Status: **Porting requirements identified; no build attempted.**

### E6 — Unity engine / RimWorld binaries (static analysis)
- `UnityPlayer.so` present locally is x86-64 Linux (`RimWorldLinux_Data/Plugins/libUnityPlayer.so` etc. not ARM64 Android). No `libunity.so`/`libil2cpp.so` ARM64 found.
- RimWorld managed/data present at `/Users/tommyhunt/Documents/Rimworld (1.6.4633, Linux)/RimWorldLinux_Data`.
- Status: **Cannot produce real Unity engine symbol/load test without ARM64 target binary.**

## What was not run (blocked)
- No devkitA64/libnx cross-build of v0.0.11 runtime/NRO.
- No Switch 2 hardware execution.
- No Unity Mono libnx2 build.
- No Unity engine ELF load test.

## Files/hashes captured
- SHA256 captured for v0.0.11 key source files: `allocator.c`, `source_rebuild.sh`, `main.c`, `probe_runtime.inc`, `stress/Stress.cs` (see task17 artifacts / command output recorded in summary docs).
