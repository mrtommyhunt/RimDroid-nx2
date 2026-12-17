#!/usr/bin/env bash
set -euxo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
runtime="$root/.runtime"
sdk="$root/.mono-sdk"
export PATH="$DEVKITPRO/devkitA64/bin:$PATH"
export ICU_NX_INSTALL_DIR="$sdk/icu/libnx"
export ROOTFS_DIR="$DEVKITPRO"
mkdir -p "$root/compiler-evidence"
python3 "$root/patch_compiler.py" "$runtime/src/mono/mono/mini/aot-compiler.c" fix
# Pinned build expects this conventional path; Debian installs libclang under LLVM.
if [ ! -f /usr/local/lib/libclang.so ]; then
    clang_so="$(find -L /usr/lib/llvm-* -name libclang.so -type f -print -quit)"
    test -n "$clang_so" && test -f "$clang_so"
    ln -s "$clang_so" /usr/local/lib/libclang.so
fi
ls -l /usr/local/lib/libclang.so
command -v llvm-ar
llvm-ar --version
cd "$runtime"
./build.sh -s mono.aotcross /p:MonoGenerateOffsetsOSGroups=libnx
export ROOTFS_DIR=
./build.sh -s mono /p:AotHostArchitecture=x64 /p:AotHostOS=linux /p:MonoCrossAOTTargetOS=libnx /p:SkipMonoCrossJitConfigure=true /p:BuildMonoAOTCrossCompilerOnly=true /p:BuildMonoAOTCrossCompiler=true
compiler="$runtime/artifacts/bin/mono/linux.x64.Debug/cross/linux-x64/libnx-arm64/mono-aot-cross"
test -x "$compiler"
"$compiler" --version
sha256sum "$compiler" > "$root/compiler-evidence/source-compiler.sha256"
core="$sdk/dotnet_runtime/artifacts/bin/mono/libnx.arm64.Debug"
framework="$sdk/dotnet_runtime/artifacts/bin/runtime/net9.0-libnx-Debug-arm64"
cp "$core/System.Private.CoreLib.dll" "$framework/System.Runtime.dll" "$root/managed/bin/Release/net9.0/Probe.dll" "$root/compiler-evidence/"
(cd "$root/compiler-evidence" && sha256sum *.dll > input.sha256)
cd "$root/compiler-evidence"
export MONO_PATH="$PWD:$core:$framework"
export MONO_LOG_LEVEL=debug MONO_LOG_MASK=asm
# Match the SDK compiler working directory: actual CoreLib and System.Runtime present locally.
"$compiler" --path="$MONO_PATH" --aot=interp,static,tool-prefix=aarch64-none-elf-,outfile=Probe.dll.o Probe.dll 2>&1 | tee source-compiler-probe.log
python3 "$root/probe_audit.py" Probe.dll Probe.dll.o | tee source-compiler-probe-audit.txt
