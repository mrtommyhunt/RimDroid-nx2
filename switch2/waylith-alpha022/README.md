# Waylith Alpha022 for kaiHEN Switch 2

Experimental opt-in startup for a private Linux Steam 1.7.5028 rev893 installation. The archive contains the ARM64 host, matching source-built CoreCLR files, original fixtures, and a desktop staging tool. No commercial binaries, patches extracted from a game or game assets are distributed.

## Installation

1. Extract the full runtime artifact on your Mac. Copy waylith-alpha022-fixtures and waylith-alpha022-runtime intact into the SD card switch folder. Copy example/coreclr-host-probe.nro into switch under the unique name Waylith-Alpha022.nro. The ELF and waylith-display.nro are unnecessary.
2. In Terminal from the extracted artifact folder run the following with .NET 10 or 11, substituting the actual SD mount. Only use trusted files from your own installation. The index is generated locally and does not authenticate third parties.

    dotnet prepare/Prepare.dll "/Users/tommyhunt/Documents/rimworld linux 1.7/RimWorld" "/Volumes/YOUR_SD"

3. Check switch/waylith-alpha022-game/compatibility.txt. The tool copies base Data/Core, Assets.zip, root IL assemblies and configuration to a new versioned folder. It excludes desktop native libraries and the desktop CoreLib. A symbol mismatch leaves original IL for startup tracing, with no VI integration. Existing destinations are refused. If interrupted, inspect any .partial- folder before retrying.
4. Launch in a fresh full-memory kaiHEN process. Press X for actual game startup, Y for the selected regression (default Graphics), or + to cancel. Use one test per launch. Save the latest boot block from the existing rimdroid-nx2-waylith.log including native frames. Report the last visible frame and staging status. A JIT request alone does not establish that Main ran.

## Scope and evidence

Alpha021 hardware evidence is attached in this branch. Reference design reviewed at https://github.com/Lazzarov/Colony-NX (docs/BUILD.md, HorizonHost, platform and game patches, VI surface and managed list). Its different revision, missing native build inputs and Switch 1 platform assumptions rule out reusing a binary. This project uses its own local IL checks for backend selection, VI surface creation and resident Vulkan dispatch, plus libounce and the guarded Switch 2 PAL. No Colony implementation files are included.

X validates the entry and a bounded local catalog before attempting coreclr_execute_assembly. New flat images need a matching digest, read-only permissions and valid MethodDef range. No new general native loader, RWX permissions or exception fallback. The bounded JIT ledger, generated-method checks, missing native imports (including audio, Steam, ImGui, VMA and Slang), input and lifecycle integration, and differences from private WaylithCLR can stop startup. No mods, DLC, save migration or working main menu are claimed. Only use a fresh private staging directory. The runtime can write inside its environment.
