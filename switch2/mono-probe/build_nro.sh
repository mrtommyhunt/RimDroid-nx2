#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
nx="$root/.mono-nx"
sdk="$root/.mono-sdk"
# CI checks out the MIT-licensed source at the release's tag commit.
test -f "$nx/native/interpreter/Makefile"
test -f "$sdk/dotnet_runtime/artifacts/bin/mono/libnx.arm64.Debug/include/mono-2.0/mono/jit/jit.h"
# Patch only the disposable checkout, not the upstream project.
python3 - "$nx/native/interpreter/Makefile" <<'PY'
import pathlib, sys
p=pathlib.Path(sys.argv[1]); s=p.read_text()
s=s.replace('$(DEVKITPRO)/libnx/switch_rules','$(DEVKITPRO)/libounce/switch2_rules')
s=s.replace('$(DEVKITPRO)/libnx/switch.specs','$(DEVKITPRO)/libounce/switch.specs')
s=s.replace('-march=armv8-a+crc+crypto -mtune=cortex-a57','$(SWITCH2_CPU)')
s=s.replace('-lnx -lm -lstdc++','-lkaihen -lnx -lm -lstdc++')
p.write_text(s)
PY
cp "$root/main.c" "$nx/native/interpreter/source/main.c"
export MONO_NX_ROOT="$sdk/dotnet_runtime"
export ICU_NX_INSTALL_DIR="$sdk/icu/libnx"
make -C "$nx/native/interpreter" MONO_NX_USE_CIMGUI=0 MONO_NX_USE_SDL2=0 MONO_NX_USE_OPENGL=0 MONO_NX_USE_OPENAL=0 TARGET=rimdroid-nx2-mono-v004 NO_ICON=1 APP_TITLE="RimDroid NX2 Mono Experiment" APP_VERSION=0.0.4
