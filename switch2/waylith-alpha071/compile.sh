#!/bin/bash
set -euo pipefail
root=switch2/waylith-alpha071
cfg=(-DIMGUI_USE_WCHAR32 -DIMGUI_ENABLE_FREETYPE -DIMGUI_DISABLE_OBSOLETE_FUNCTIONS -DIMGUI_DISABLE_WIN32_FUNCTIONS -DIMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS -DIMGUI_DISABLE_DEMO_WINDOWS -DIMGUI_DISABLE_DEBUG_TOOLS -Iimgui57 -std=gnu++17 -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti)
src=(imgui57/imgui{,_draw,_tables,_widgets}.cpp imgui57/misc/freetype/imgui_freetype.cpp "$root/gui59.cpp")
if [[ $1 == test ]];then
  g++ "${cfg[@]}" -DRD57_TEST -I/usr/include/freetype2 "${src[@]}" -lfreetype -o /tmp/ui57
  /tmp/ui57
  exit
fi
bin="$DEVKITPRO/devkitA64/bin/aarch64-none-elf"
export PATH="$DEVKITPRO/devkitA64/bin:$PATH"
export CCACHE_DIR=/work/.ccache CCACHE_MAXSIZE=1500M CCACHE_COMPILERCHECK=content
flags="-march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE -D__SWITCH__ -I$DEVKITPRO/libounce/include -ffunction-sections -fdata-sections"
cmake -G Ninja -S ft57 -B /tmp/ft57 -DCMAKE_SYSTEM_NAME=Generic -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
 -DCMAKE_C_COMPILER="$bin-gcc" -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_AR="$bin-ar" -DCMAKE_RANLIB="$bin-ranlib" \
 -DCMAKE_C_FLAGS="$flags" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" -DBUILD_SHARED_LIBS=OFF \
 -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON
cmake --build /tmp/ft57 --target freetype -j4
mkdir -p /tmp/ui57
pids=()
for file in "${src[@]}";do
  ccache "$bin-g++" $flags "${cfg[@]}" -O1 -DNDEBUG -I/tmp/ft57/include -Ift57/include -c "$file" -o "/tmp/ui57/$(basename "$file").o" &
  pids+=($!)
done
for pid in "${pids[@]}";do wait "$pid";done
"$bin-ld" -r /tmp/ui57/*.o /tmp/ft57/libfreetype.a -o display/ui57.o

