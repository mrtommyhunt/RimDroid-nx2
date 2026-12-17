#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euxo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
sdk="$root/.mono-sdk/dotnet_runtime"
compiler="$sdk/artifacts/bin/mono/linux.x64.Debug/cross/linux-x64/libnx-arm64/mono-aot-cross"
core="$sdk/artifacts/bin/mono/libnx.arm64.Debug"
framework="$sdk/artifacts/bin/runtime/net9.0-libnx-Debug-arm64"
export PATH="$DEVKITPRO/devkitA64/bin:$PATH"
mkdir -p "$root/aot-input" "$root/aot-output" "$root/aot-evidence"
test -x "$compiler"
aarch64-none-elf-readelf -hW "$compiler" | tee "$root/aot-evidence/compiler-file.txt"
grep -E "Machine:.*X86-64" "$root/aot-evidence/compiler-file.txt"
ldd "$compiler" | tee "$root/aot-evidence/compiler-ldd.txt"
! grep -q 'not found' "$root/aot-evidence/compiler-ldd.txt"
"$compiler" --version | tee "$root/aot-evidence/compiler-version.txt"
sha256sum "$compiler" > "$root/aot-evidence/compiler-sha256.txt"
cp "$core/System.Private.CoreLib.dll" "$framework/System.Runtime.dll" "$framework/System.Threading.dll" "$framework/System.Threading.Thread.dll" "$root/managed/bin/Release/net9.0/Probe.dll" "$root/stress/bin/Release/net9.0/Stress.dll" "$root/aot-input/"
(cd "$root/aot-input" && sha256sum *.dll > "$root/aot-evidence/managed-inputs.sha256")
# This is Mono's interpreter AOT flag, not Linux full-AOT or NativeAOT.
# Pinned source accepts interp-only AOT images in MONO_AOT_MODE_INTERP.
# Compile the exact metadata copies which will be packaged on SD.
cd "$root/aot-input"
export MONO_PATH="$root/aot-input:$core:$framework"
: > "$root/aot-evidence/registration.h"
for dll in System.Private.CoreLib.dll System.Runtime.dll System.Threading.dll System.Threading.Thread.dll Probe.dll Stress.dll; do
    object="$root/aot-output/$dll.o"
    "$compiler" --path="$MONO_PATH" --aot=interp,static,tool-prefix=aarch64-none-elf-,outfile="$object" "$dll" 2>&1 | tee "$root/aot-evidence/$dll.aot.log"
    test -s "$object"
    if [ "$dll" = Stress.dll ]; then
        python3 "$root/name_table.py" "$dll" "$object" "$root/aot-evidence/rd_stress_identity.h" | tee "$root/aot-evidence/$dll.name-table.txt"
    else
        python3 "$root/name_table.py" "$dll" "$object" | tee "$root/aot-evidence/$dll.name-table.txt"
    fi
    aarch64-none-elf-readelf -hW "$object" > "$root/aot-evidence/$dll.elf-header.txt"
    grep -E 'Machine:.*AArch64' "$root/aot-evidence/$dll.elf-header.txt"
    grep -E 'Type:.*REL' "$root/aot-evidence/$dll.elf-header.txt"
    aarch64-none-elf-readelf -SW "$object" > "$root/aot-evidence/$dll.sections.txt"
    aarch64-none-elf-readelf -rW "$object" > "$root/aot-evidence/$dll.relocations.txt"
    aarch64-none-elf-nm -a "$object" > "$root/aot-evidence/$dll.symbols.txt"
    # Static registration symbol is taken from the actual emitted object; no guessed address.
    sym="$(aarch64-none-elf-nm -g --defined-only "$object" | awk '$NF ~ /^mono_aot_module_[A-Za-z0-9_]+_info$/ {print $NF}')"
    test "$(printf '%s\n' "$sym" | wc -l)" -eq 1
    test -n "$sym"
    printf 'RD_REGISTER(%s, "%s");\n' "$sym" "$dll" >> "$root/aot-evidence/registration.h"
done
for sym in interp_to_native_trampoline native_to_interp_trampoline; do
    grep -E "[[:space:]]$sym$" "$root/aot-evidence/System.Private.CoreLib.dll.symbols.txt"
done
# Check real section flags; reject writable+executable sections in generated objects.
python3 - "$root/aot-evidence" <<'PY'
import pathlib,re,sys
for f in pathlib.Path(sys.argv[1]).glob("*.sections.txt"):
    for line in f.read_text().splitlines():
        # readelf -SW columns: name,type,address,offset,size,entrysize,flags,link,info,align
        m=re.match(r"\s*\[\s*\d+\]\s+\S+\s+\S+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+([A-Z]+)\s+\d+",line)
        if m and "W" in m[1] and "X" in m[1]:
            raise SystemExit(f"Unsafe W+X section: {f}: {line}")
PY
(cd "$root/aot-output" && sha256sum *.o > "$root/aot-evidence/objects.sha256")

python3 "$root/audit_aot.py" "$root/aot-evidence" | tee "$root/aot-evidence/trampoline-audit.txt"

python3 "$root/probe_audit.py" "$root/aot-input/Probe.dll" "$root/aot-output/Probe.dll.o" "$root/aot-evidence/rd_probe_identity.h" | tee "$root/aot-evidence/probe-metadata-audit.txt"
