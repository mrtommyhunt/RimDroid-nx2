#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
sdk="$root/.mono-sdk"
out="$root/artifact"
mkdir -p "$out/switch" "$out/rimdroid-nx2-v006/"{etc,lib_net9.0,framework_net9.0}
cp "$root/.mono-nx/native/interpreter/rimdroid-nx2-mono-v006.nro" "$out/switch/"
cp "$root/managed/bin/Release/net9.0/Probe.dll" "$out/rimdroid-nx2-v006/"
cp "$root/config.ini" "$out/rimdroid-nx2-v006/"
cp "$sdk/icu/libnx/share/icu/77.1/icudt77l.dat" "$out/rimdroid-nx2-v006/etc/"
cp "$sdk/dotnet_runtime/artifacts/bin/mono/libnx.arm64.Debug/"*.dll "$out/rimdroid-nx2-v006/lib_net9.0/"
cp "$sdk/dotnet_runtime/artifacts/bin/runtime/net9.0-libnx-Debug-arm64/"*.dll "$out/rimdroid-nx2-v006/framework_net9.0/"
cp "$root/README.md" "$out/"
cp "$root/.mono-nx/LICENSE" "$out/LICENSE-mono-nx.txt"
cp "$root/../../LICENSE" "$out/LICENSE-RimDroid.txt"
cp "$root/../../LICENSES/SWITCH2-SDK.txt" "$out/"
# Upstream runtime and ICU notices fetched from the public source trees in CI.
cp "$root/.notices/"* "$out/"
(cd "$out" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
test -s "$out/rimdroid-nx2-v006/lib_net9.0/System.Private.CoreLib.dll"
test -s "$out/rimdroid-nx2-v006/framework_net9.0/System.Runtime.dll"
test -s "$out/rimdroid-nx2-v006/etc/icudt77l.dat"
test -s "$out/rimdroid-nx2-v006/Probe.dll"
