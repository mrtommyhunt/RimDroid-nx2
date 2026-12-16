# v0.0.4: native ARM64 Mono experiment

Fixed game target: RimWorld 1.6.4633 rev1270 / Unity 2022.3.35f1 / Linux Steam / vanilla.
The supplied Task 9 summary identifies Android Unity Activity/JNI startup, managed bridge injection,
244 generated il2cpp API names, native bionic/ELF shims and Unity-specific entrypoints. macOS
Mach-O ctypes smoke passed but is not evidence of Horizon or Android ELF compatibility.
No full Task 9 files were attached.

## Runtime choice and hard blocker
RimDroid's [NativeMono.java](https://github.com/udarmolota/RimDroid/blob/82befdf8dddb6e24a03678467f308d5ea0514929/app/src/main/java/com/rimdroid/game/NativeMono.java)
and NOTICE identify the stripped Android ARM64 Mono build as Unity-Technologies/mono commit
[c11bc9adba5d9dcad976d64b295bca8424fa41cd](https://github.com/Unity-Technologies/mono/commit/c11bc9adba5d9dcad976d64b295bca8424fa41cd).
No exact configure flags found. Native il2mono core requires every macro symbol at startup;
api_more.c resolves additional functions lazily. MONO_REQUIRED_SYMBOLS.csv contains
89 mandatory and 47 distinct additional lazy names, derived from pinned source; not an export or signature verification.

[mono-nx](https://github.com/exelix11/mono-nx/tree/fec057748af9121d5cf363e772e817908d57c191) is MIT licensed,
a distinct .NET 9 Mono interpreter/AOT implementation. The SDK release rel-3 is pinned by SHA-256
3248d136503e50af337b0ba373771d471fb48a85bf777b5010e570f47de2c098.
This is independently licensed upstream, not unlicensed terrabuilder code. terrabuilder-nx2
reports its .NET 9 AOT path uses newlib/libnx archives; its no-license overlay is not copied.
The .NET 9 runtime is **not Unity Mono and not a drop-in substitute**.
The upstream fork [code allocator](https://github.com/exelix11/dotnet_runtime/blob/289cdaa5d288809891e3e2fbac82cd6e0cdcfcd7/src/mono/mono/utils/mono-codeman-libnx.c)
requires JitType_CodeMemory and assumes writes hit a physical RX alias. kaiHEN's persistent
RO staging design is different: explicit publication is required. Interpreter mode can still
require native trampolines. Therefore the NRO checks actual Jit.type and refuses to initialize
the unmodified runtime on another backend. No fake PASS, no direct private RO calls, no
bypass of the allocator's check. A proper port requires source rebuild with a publication-aware
allocator, auditing all trampoline and patch sites, thread synchronization, TLS/GC/signals.
The source inspected is the fork branch revision, not a proven byte-for-byte source match to the
SDK binary. The SDK's provenance is the tagged upstream release and published hash.

## Build and test
CI builds the original C# test with .NET 9; host execution is CoreCLR, not Mono.
CI attempts the real native link of the upstream ARM64 Mono static SDK and support sources
using pinned ounce-devkit; no fallback NRO is uploaded on link failure.
Original C main calls real Mono embedding APIs only when backend gate passes.
Native-to-managed invocation tests return 42 independently from each original method.
A managed P/Invoke test is deferred. The source-based Mono rebuild is not attempted here.
The SDK package versions are rolling and printed by CI.

If an NRO artifact exists, extract its SD layout: switch/rimdroid-nx2-mono-v004.nro and
rimdroid-nx2-v004/ (managed assembly, config, runtime and ICU). No game files.
Launch from a fresh homebrew process. Press A once; if backend check blocks initialization,
send log, stop. If it passes, expect Mono init, original assembly, Answer/Allocation/Reflection/
Exceptions/Collect returning 42, cleanup returned. Press + to exit if prompted.
If crash/freeze, stop and retain sdmc:/rimdroid-nx2-v004-XX.txt.
Do not repeatedly launch Mono in same process (upstream warns of reload failure).
No claim of safe Unity compatibility or hardware managed execution before testing.
The MIT mono-nx support includes a custom heap split and runtime cleanup; .NET runtime/ICU third-party
notices go in the package. No code from unlicensed terrabuilder-nx2 or ounce-the-spire-2.
