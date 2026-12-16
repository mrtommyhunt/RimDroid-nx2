#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
sdk="$root/.mono-sdk"
out="$root/artifact"
mkdir -p "$out/switch" "$out/rimdroid-nx2-v004/"{etc,lib_net9.0,framework_net9.0}
cp "$root/.mono-nx/native/interpreter/rimdroid-nx2-mono-v004.nro" "$out/switch/"
cp "$root/managed/bin/Release/net9.0/Probe.dll" "$out/rimdroid-nx2-v004/"
cp "$root/config.ini" "$out/rimdroid-nx2-v004/"
cp "$sdk/icu/libnx/share/icu/77.1/icudt77l.dat" "$out/rimdroid-nx2-v004/etc/"
cp "$sdk/dotnet_runtime/artifacts/bin/mono/libnx.arm64.Debug/"*.dll "$out/rimdroid-nx2-v004/lib_net9.0/"
cp "$sdk/dotnet_runtime/artifacts/bin/runtime/net9.0-libnx-Debug-arm64/"*.dll "$out/rimdroid-nx2-v004/framework_net9.0/"
cp "$root/README.md" "$out/"
cp "$root/.mono-nx/LICENSE" "$out/LICENSE-mono-nx.txt"
cp "$root/../../LICENSE" "$out/LICENSE-RimDroid.txt"
cp "$root/../../LICENSES/SWITCH2-SDK.txt" "$out/"
# Upstream runtime and ICU notices fetched from the public source trees in CI.
cp "$root/.notices/"* "$out/"
(cd "$out" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
