# RimDroid-NX2 Waylith v0.0.3

Target: user-owned Steam Linux RimWorld **1.7.5028 rev893** (confirmed by user).
This is the first independent platform diagnostic, **not a bootable game/engine or linked CoreCLR runtime**.

## Hardware
Use the new NRO only with the existing known-working kaiHEN/libounce setup and full application memory. Preserve v012 and its SD folders. Copy `rimdroid-nx2-waylith-v003.nro` to a new folder under `sdmc:/switch/`. Press A once. The console temporarily closes; the native Vulkan test logs GPU version, feature/format/extension presence and queue selection, creates one logical device and one 4 KiB host-coherent transfer buffer, submits a single fill, waits five seconds and compares all 1024 words. The fence timeout is a wait bound, not a guarantee that driver calls return. On unknown completion, no application cleanup of in-flight resources is attempted and the process exits. No surface or swapchain is created. Press + to exit after completion. Send `sdmc:/rimdroid-nx2-waylith.log`. No game files needed.

## Local game metadata inventory
Run from this branch with a .NET 10 SDK:

```sh
dotnet build switch2/waylith/inventory/Inventory.csproj -c Release
dotnet switch2/waylith/inventory/bin/Release/net10.0/Inventory.dll "/path/to/RimWorld" > waylith-inventory.json
```

Only metadata is parsed; no game assembly is loaded or executed. Scope: DLLs up to four directory levels, symlinks skipped, maximum 4096 DLLs. It inventories assembly references, PE machine and CLI flags, managed-native-header presence, and declared P/Invoke module/entrypoint pairs. It is not a full native ELF import audit or ReadyToRun conversion. Review JSON before sharing (relative filenames and identifiers, no binary blobs). Do not commit game files. `--self` checks an original fixture, not the game.

## Next gates
1. Audit source-built .NET 10 PAL/VM against Ounce, including executable/data mapping, GC suspension, TLS/reaper, unwind, P/Invoke and IL-only dependency checks.
2. Adapt source with an independently reviewed exact-range write/reader-lifetime contract; refuse unsafe mutable executable code, incomplete publication or unsupported reclaims. Do not use generic process mappings in place of kaiHEN publication.
3. Link matching native runtime/IL CoreLib/host and run a bounded original managed test, then GC/threads and native graphics interop. No game startup before those gates.
4. Adapt Waylith windowing on 1.7.5028 using the public Android adapter as reference, Vulkan surface/present, input/audio/native dependency tests, shader compilation, and only then consider loading the user-owned game locally.

No proprietary files are shipped. This branch contains original diagnostic code and the existing project Makefile template. See SOURCE_AUDIT.md.

## Logging
One append-only file at `sdmc:/rimdroid-nx2-waylith.log` across boots. Each boot adds a timestamp and version. Lines are flushed to the filesystem and synced on clean exit. Back it up and rename or delete it manually when it grows large. Existing v001 logs remain untouched.

## v0.0.3 status
The original .NET 10 workload in managed/ exercises arithmetic, allocation, GC, exceptions and a bounded thread join on the host in CI. It is not embedded in the NRO. The NRO still runs the native Vulkan diagnostic. CoreCLR integration and target runtime build remain pending. Logging uses one append-only file across versions from v003 onward.

## v0.0.3
The v002 hardware log is archived in evidence/. CoreCLR source pins and remaining integration work are documented in CORECLR.md. The NRO still runs the Vulkan probe and appends to the same log.
