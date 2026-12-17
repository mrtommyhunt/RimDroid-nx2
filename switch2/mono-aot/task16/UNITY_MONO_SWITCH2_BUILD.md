# Unity Mono Switch 2 build and port plan

## Scope and evidence labels

Target chain: **RimDroid-NX2 v0.0.10 diagnostic** → **Unity Mono `c11bc9adba5d9dcad976d64b295bca8424fa41cd`** → **ARM64 Switch 2 rehosting** → **RimWorld `1.6.4633 rev1270` / Unity 2022.3.35f1**.

- **Verified source inspection:** Unity Mono checkout `unity-mono-c11bc9ad`, RimDroid-NX2 v0.0.9/v0.0.10 clones, local rehosting source clones.
- **Verified local metadata inspection:** RimWorld managed assemblies with `System.Reflection.Metadata`.
- **User-reported hardware:** v0.0.10 genuine managed `Probe.Answer()` returned boxed Int32 `42` with guards enabled. Not re-executed by this assistant.
- **Not executed:** Unity Mono host build, Unity Mono cross build, AOT object generation, Switch 2 launch, RimWorld launch.
- **Not available locally:** Android ARM64 `UnityPlayer.so`/`libunity.so`/`libil2cpp.so`, Switch 2 hardware, kaiHEN runtime, devkitA64/libnx toolchain. The only local `UnityPlayer.so` is x86-64.
- No original game or Unity file was modified; no proprietary binary or copyrighted game code is included here.

## Non-negotiable gates

1. Keep the v0.0.10 success labeled as **user report** until a complete hardware log is available to the assistant.
2. Do not treat .NET 9 Mono artifacts as Unity artifacts. The corlib, BCL, AOT objects, ICU data, config layout, and build flags are not transferable.
3. Fix or gate the AOT class-name emitter before any large assembly AOT work. See `AOT_NAME_CACHE_ROOT_CAUSE.md`.
4. Keep executable-memory guards armed. Fail closed on dynamic allocation, publication, live patching, unexpected JIT backend, reader-lease violation, or unsized cache flush.
5. Do not modify RimWorld assemblies. Integration must be a separate native loader/runtime layer.
6. Respect licenses and ownership. `abreloaded_nx2`, `OunceDew-Valley`, and `libounce` carry MIT-style licenses in the inspected clones; `kaihen` is GPLv2. Review compatibility before distributing any combined artifact.

## Source pins and known constants

| Item | Value / evidence |
|---|---|
| Unity Mono pin | `c11bc9adba5d9dcad976d64b295bca8424fa41cd` |
| Diagnostic runtime pin | .NET 9 Mono `289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7`, groundwork only |
| v0.0.10 source HEAD | `4761869373e1bea8a74da4e51adc3e68975e9d8f` |
| Unity corlib interface GUID | `1A5E0066-58DC-428A-B21C-0AD6CDAE2789` from `configure.ac:58-73` |
| Build system | Unity Mono autotools (`autogen.sh`, `configure.ac`), not the .NET CMake `build.sh` |
| AOT compiler binary observed in tree | Regular `mono` driver with `--aot=...`; no separate `mono-aot-cross` target was found in this Unity Mono checkout |
| AOT options accepted by source | `interp`, `static`, `outfile=`, `tool-prefix=` at `aot-compiler.c:8273-8329` |
| Target triple support | `aarch64-*` → `TARGET=ARM64`, `arch_target=arm64`, `AOT_SUPPORTED=yes` at `configure.ac:4719-4727` |
| Cross mode | `host != target` defines `MONO_CROSS_COMPILE` at `configure.ac:4759-4760` |
| Cross offsets | `--with-cross-offsets=<file>` at `configure.ac:4344-4345` |
| Runtime presets | `unityjit` and `unityaot` logic at `configure.ac:1604-1613`; `--help` text lists `unityjit`, while the `unityaot` branch exists but is not listed; verify actual configure output before use |

## Stage 0 — Isolated workspace

```bash
set -euo pipefail
WORK=${HOME}/rimdroid-unity-mono-work
mkdir -p "$WORK"/{src,build,out,logs}
cd "$WORK/src"

git clone https://github.com/Unity-Technologies/mono.git unity-mono-c11bc9ad
cd unity-mono-c11bc9ad
git checkout c11bc9adba5d9dcad976d64b295bca8424fa41cd
git rev-parse HEAD | tee "$WORK/logs/unity-mono-head.txt"

./autogen.sh
./configure --help | tee "$WORK/logs/configure-help.txt"
```

Stop if HEAD differs. Do not apply any patch to a shared checkout. All changes live in isolated build copies.

## Stage 1 — Host Unity Mono validation (no device)

Purpose: prove the Unity-profile Probe and checked lookup behavior before cross work.

Candidate host configure command; do not claim it is valid until `configure-help.txt` has been reviewed and the exact command is recorded:

```bash
cd "$WORK/build"
mkdir -p host
cd host
"$WORK/src/unity-mono-c11bc9ad/configure" \
  --prefix="$WORK/out/host-install" \
  --with-runtime-preset=unityjit \
  --with-unityjit=yes \
  --with-unityaot=yes \
  --with-sgen=yes \
  --disable-boehm \
  2>&1 | tee "$WORK/logs/host-configure.log"

make -j"$(sysctl -n hw.ncpu)" 2>&1 | tee "$WORK/logs/host-make.log"
make install 2>&1 | tee "$WORK/logs/host-install.log"
```

Required assertions after build:

```bash
"$WORK/out/host-install/bin/mono" --version | tee "$WORK/logs/host-mono-version.txt"
grep -R "MONO_CORLIB_VERSION" config.h | tee "$WORK/logs/host-corlib-guid.txt"
```

Expected GUID record: `1A5E0066-58DC-428A-B21C-0AD6CDAE2789`. Do not proceed if `DISABLE_AOT` or interpreter removal appears in `config.h`.

Build a **Unity-profile** `Probe.dll` from the same C# source as v0.0.10. Do not copy the .NET 9 DLL. Assert with `System.Reflection.Metadata`:

- assembly `Probe`;
- TypeDef `0x02000002` = `RimDroidNX2.Probe`;
- MethodDef `0x06000001` = `Answer`, public static, zero parameters, `I4` return;
- record SHA-256 and MVID.

Host embedding test order:

1. `mono_jit_init_version(..., "v4.0.30319")`.
2. `mono_domain_assembly_open(domain, "Probe.dll")`.
3. log image name, filename, assembly name, GUID/MVID.
4. decode TypeDef/MethodDef rows.
5. `mono_class_from_name_checked()` with `MonoError` logging.
6. public `mono_class_from_name()` comparison.
7. direct checked token lookup only after verified AOT miss and no error.
8. method owner/token/flags/signature checks.
9. `mono_runtime_invoke()`, exception class check, boxed `System.Int32` check, unbox and compare `42`.

Run twice: AOT mode unset, then `MONO_AOT_MODE_INTERP` if this build supports it. Label both as **host-only**.

## Stage 2 — Switch 2 cross offsets and cross AOT compiler

Unity's `mono/tools/offsets-tool/offsets-tool.py` has explicit ABIs for Linux, macOS/iOS, and Android, but no `aarch64-none-elf` / Switch 2 target in this checkout. Add a target entry rather than reusing Linux offsets blindly:

- target define: `TARGET_ARM64`;
- `MONO_CROSS_COMPILE`, `USE_MONO_CTX`;
- include paths from `$DEVKITPRO/devkitA64` and `$DEVKITPRO/libnx`/`libounce`;
- sysroot headers must match the final ARM64 runtime build.

Then generate offsets from a target-configured tree containing `config.h`:

```bash
export DEVKITPRO=${DEVKITPRO:?set devkitPro root}
export PATH="$DEVKITPRO/devkitA64/bin:$PATH"

python3 "$WORK/src/unity-mono-c11bc9ad/mono/tools/offsets-tool/offsets-tool.py" \
  --libclang "$LIBCLANG_PATH" \
  --monodir "$WORK/src/unity-mono-c11bc9ad" \
  --targetdir "$WORK/build/target-config" \
  --abi=aarch64-none-elf \
  --sysroot="$DEVKITPRO/devkitA64/aarch64-none-elf" \
  --prefix="$DEVKITPRO/libnx/include" \
  --outfile="$WORK/out/arm64-switch2-offsets.h" \
  2>&1 | tee "$WORK/logs/offsets.log"
```

The `--abi` string and include roots are **candidate inputs**; the offsets tool must be patched and the generated header reviewed. Record the exact command, libclang version, compiler version, and header SHA-256.

Build the cross-configured Unity Mono host executable:

```bash
mkdir -p "$WORK/build/cross"
cd "$WORK/build/cross"
"$WORK/src/unity-mono-c11bc9ad/configure" \
  --build=x86_64-apple-darwin \
  --host=x86_64-apple-darwin \
  --target=aarch64-none-elf \
  --with-cross-offsets="$WORK/out/arm64-switch2-offsets.h" \
  --with-runtime-preset=unityaot \
  --with-unityaot=yes \
  --with-sgen=yes \
  --disable-boehm \
  2>&1 | tee "$WORK/logs/cross-configure.log"

make -j"$(sysctl -n hw.ncpu)" 2>&1 | tee "$WORK/logs/cross-make.log"
```

Record the produced AOT-capable `mono` executable path as `$CROSS_MONO`. Confirm:

```bash
"$CROSS_MONO" --aot=help | tee "$WORK/logs/aot-help.txt"
file "$CROSS_MONO" | tee "$WORK/logs/cross-mono-file.txt"
shasum -a 256 "$CROSS_MONO" | tee "$WORK/logs/cross-mono-sha256.txt"
```

Stop conditions: missing `--aot=interp`, missing `aarch64` target, cross offsets header mismatch, AOT disabled, or any compile failure.

## Stage 3 — Unity-profile AOT artifacts

AOT-compile only synthetic/allowlisted assemblies first. Candidate form:

```bash
export PATH="$DEVKITPRO/devkitA64/bin:$PATH"
AOT_IN="$WORK/out/aot-input"
AOT_OBJ="$WORK/out/aot-output"
mkdir -p "$AOT_IN" "$AOT_OBJ"

cp "$WORK/out/unity-profile/Probe.dll" "$AOT_IN/"
cp "$UNITY_CORLIB_DIR/mscorlib.dll" "$AOT_IN/"

export MONO_PATH="$AOT_IN:$UNITY_CORLIB_DIR:$UNITY_FACADE_DIR"
(
  cd "$AOT_IN"
  "$CROSS_MONO" --aot=interp,static,tool-prefix=aarch64-none-elf-,outfile="$AOT_OBJ/Probe.dll.o" Probe.dll
  "$CROSS_MONO" --aot=interp,static,tool-prefix=aarch64-none-elf-,outfile="$AOT_OBJ/mscorlib.dll.o" mscorlib.dll
)
```

Do not assume this exact flag string is valid until Stage 2's `aot-help` confirms it. Replace `$UNITY_CORLIB_DIR` and `$UNITY_FACADE_DIR` with the exact Unity profile used by the host build.

For every object, record and assert:

- SHA-256 of input DLL and output object;
- ELF machine `AArch64` and type `REL`;
- no writable+executable section;
- no `TEXTREL` in the final linked NRO;
- relocations dumped;
- global `mono_aot_module_*_info` symbol extracted from actual `nm` output;
- corlib contains `interp_to_native_trampoline` and `native_to_interp_trampoline`;
- AOT `class_name_table` contains every expected top-level TypeDef token, with the emitter fix from `AOT_NAME_CACHE_ROOT_CAUSE.md`;
- registration header generated from actual symbols, never hand-written.

Do not reuse any .NET 9 AOT evidence, trampoline CSV, or GUID.

## Stage 4 — Runtime port mapping

Port the safety model, not v0.0.10 object code.

| v0.0.10 source | Unity Mono target | Required behavior |
|---|---|---|
| `allocator.c` | new libnx code-manager backend + `mono/utils/mono-codeman.c` | exact-range one-shot publication; owner checks; reader lease; close checks; unsized flush abort |
| `rd_nx_jit_publish_new` via `mono_codeman_disable_write_range_ex` | `MINI_END_CODEGEN` at `mono/mini/mini-runtime.h:642`; `mono/mini/mini.c:2331-2351` | pass real `size`; refuse `size <= 0`, overlap, republish, and unknown-size paths |
| `source_rebuild.sh` guarded patch sites | `mono/mini/tramp-arm64.c:33-50`, `mono/mini/mini-arm64.c:843/1008/5495/5519`, `mono/mini/mini.c` | fail closed before live callsite/jump/PLT/thunk/code/breakpoint writes |
| `mono-mmap-libnx.c` guards | new Unity libnx mmap backend | block executable `mono_valloc`, `mono_valloc_aligned`, and `mono_mprotect`; block protection changes outside owned heap |
| `probe_runtime.inc` | `mono/metadata/class.c` isolated diagnostic append | exact MVID, TypeDef/MethodDef identity, checked lookup, verified AOT miss, checked token lookup, class init, method signature |
| `trace_aot.py` | Unity `mono/mini/aot-runtime.c` around `2859-2955` | log bucket/hash/entry/next/nested error/definite miss; add `table_size == 0` guard before modulus |
| `emit_class_name_table` fix | Unity `mono/mini/aot-compiler.c:11028-11101` | fail on skipped TypeDef or emit from raw metadata |
| `rd_aot_modules.h` | Unity `mono/mini/aot-runtime.c:2633-2641` | register only audited `mono_aot_module_*_info` symbols |
| config paths | new Unity config | Unity BCL/profile dirs, not `lib_net9.0;framework_net9.0`; no .NET 9 ICU unless specifically required and verified |

Important signature difference: Unity `mono_arch_patch_code_new` takes `MonoCompile *cfg, MonoDomain *domain, guint8 *code, MonoJumpInfo *ji, gpointer target` at `mini-arm64.c:1008`. Do not reuse the v0.0.9 four-argument patch text.

## Stage 5 — Staged on-device experiment

Only after Stages 0-4 pass. Use a fresh homebrew process each attempt.

1. build/runtime identity and SHA-256 manifest;
2. SDK JIT backend preflight, then close preflight mapping;
3. dependency presence check, not load;
4. set `MONO_AOT_MODE_INTERP` before runtime init;
5. register static AOT modules;
6. arm static-only guard: no dynamic executable allocation, publication, or mutation;
7. application config and `mono_jit_init_version`;
8. open Probe assembly and log image identity/MVID;
9. decode TypeDef/MethodDef rows;
10. checked name lookup with `MonoError`;
11. public lookup comparison;
12. verified-miss-only checked token lookup;
13. class identity and init checks;
14. method identity and signature checks;
15. `mono_runtime_invoke()`;
16. exception-class check; boxed `System.Int32` check; unbox and compare `42`;
17. cleanup and fresh process before relaunch.

Pass criteria: all expected stage lines, no guard abort, real metadata identity, static `Int32 Answer()`, `exc == NULL`, unboxed `42`, and `GENUINE MANAGED INVOCATION PASS`.

Stop criteria: class lookup failure without metadata row, any `MonoError`, definite miss without verified trace, direct token failure, dynamic code request, unexpected JIT backend, reader-lease violation, hang, or thread/signal anomaly.

## Stage 6 — Rehosting substrate comparison

| Source | License in inspected clone | Useful component | Constraint |
|---|---|---|---|
| `abreloaded_nx2` | MIT | Switch `.so` loader lineage, JNI fake, Vulkan/AAudio/OpenSLES shims, allocator patch derivation | Contains no game code; reuse only under license terms |
| `terrabuilder-nx2` | no top-level license file found in this clone | comparative Switch 2 port source | Treat as unlicensed until verified; do not copy code |
| `OunceDew-Valley` | MIT | Switch 2 Unity/game porting patterns | Re-audit for current Unity Mono path |
| `ounce-the-spire-2` | no top-level license file found in this clone | comparative Ounce port patterns | Treat as unlicensed until verified |
| `libounce` | ISC-style libnx license | devkitPro Switch 2 rules, OunceVK/native window/display definitions | Toolchain/runtime API differences from Android remain |
| `kaihen` | GPLv2 | JIT publication/range API used by v0.0.10 allocator | Review GPLv2 compatibility before distribution; do not assume MIT-only artifact |

The loader must provide Android-compatible substitutions for `android/log.h`, JNI, pthread/bionic behavior, plugin/`dlopen` fallback, filesystem paths, and Vulkan/EGL/GLES surface creation. Those substitutions belong in the separate loader layer, not in Unity Mono or game assemblies.

## Stage 7 — First-playable dependency order

1. Unity host Mono builds and Unity-profile Probe passes.
2. AOT emitter gate/fix passes negative and positive fixtures.
3. Unity ARM64 cross AOT artifacts pass ELF/symbol/trampoline/cache audits.
4. Switch 2 static-only Mono brings up runtime initialization with all guards armed.
5. On-device Probe returns genuine `42`.
6. Native loader resolves required Mono ABI surface (see `UNITY_ARM64_IMPORT_MATRIX.csv`).
7. Unity config/profile/ICU/BCL layout starts with no game assemblies.
8. Managed compatibility risks are handled (see `RIMWORLD_MANAGED_COMPATIBILITY.csv`): Steam P/Invoke, Burst early init, Reflection.Emit/dynamic methods, Android JNI module, text/font modules.
9. Load `Assembly-CSharp-firstpass.dll`, then `Assembly-CSharp.dll`, with stage logs and fail-closed guards.
10. Only after startup passes, attempt first world/colony render.

A first playable colony is not accepted until startup logs, no guard violations, input/render/audio shims, save/load paths, and managed exception logs are all recorded. No bytecode patching, guard bypass, or proprietary file modification is permitted.

## Current blockers

- No Switch 2 hardware, kaiHEN, devkitA64/libnx toolchain, or device logs available to this assistant.
- No Unity Mono cross build or AOT object generated here.
- No local Android ARM64 Unity binaries; the local `UnityPlayer.so` is x86-64.
- Unity offsets tool lacks a Switch 2 ABI entry.
- No separate `mono-aot-cross` target observed in this Unity Mono checkout; the cross AOT path must be validated through the configured `mono --aot` driver.
