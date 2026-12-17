# Waylith v0.0.8 — read-only assembly snapshot
Target RimWorld Linux Steam 1.7.5028 rev893. No game files or managed execution on Switch 2. Original v006/v007 mapper, thread adapter, guards and logs retained. v007 source build produced coreclr-host-probe.nro; first CI failed only at nm PATH verification, corrected separately on v007.
 
## Hardware
Copy rimdroid-nx2-waylith-v008.nro into sdmc:/switch/ and copy the packaged WaylithFixture.dll into sdmc:/switch/waylith-v008/WaylithFixture.dll. Use matching pair from same artifact. ELF and other fixture files not needed. Press A once then + at completion. Send new boot section from sdmc:/rimdroid-nx2-waylith.log. Expected mapper/thread tests and PAL assembly snapshot PASS; no managed invocation. A missing or modified DLL fails closed.

## Contract
Explicit NativeMapReadOnlyAssembly accepts only the original fixture path, page-aligned offset, nonzero bounded length inside exact file size. Opens its own FsFile in read mode via fsdevGetDeviceFileSystem and fsFsOpenFile; exact offset fsFileRead loop, checks size and build-generated FNV-1a checksum (not a cryptographic security boundary), PE signature, exact length and zero padding. Uses unchanged v006 ownership tracker and kaihenMapJitImage mapping into read-only pages. No fixed mapping, writeback, executable publication, foreign descriptor reads or permission changes. Generic NativeMap file descriptor path and pread remain denied. This is a bounded diagnostic, not transparent mmap or PE loader support.

Hosted C# fixture tests run on CI host .NET 10 only. Artifact zip SHA256SUMS verifies fixture and NRO. Full guarded build links runtime but never calls coreclr_initialize; file snapshot is not assembly load.
