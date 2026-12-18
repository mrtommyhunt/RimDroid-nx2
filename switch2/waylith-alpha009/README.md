# Waylith Alpha009 — classic GC write-barrier startup experiment

Target: user's own RimWorld 1.7.5028 rev893 (Linux Steam). Not a playable build. No proprietary binaries or game files included. Runtime: pinned MIT pixelomer/dotnet-runtime 4a1e59e06fba330166a070eab784cc37a3232f6a; original adapter GPL-3.0-or-later.

Install example/coreclr-host-probe.nro under /switch/waylith-alpha009/. Copy waylith-alpha009-fixtures/ and waylith-alpha002-runtime/ into /switch/ with these exact folder names. Preserve the old builds, game directory, and sdmc:/rimdroid-nx2-waylith.log. ELF is for crash symbolization only; do not place it on SD. Launch, wait for native regressions, press Y once for guarded coreclr_initialize, or + to exit. Send the new appended boot section through the last line/crash tail. Fresh process before another attempt.

Alpha009 requests DOTNET_GCWriteBarrier=3, logs actual GC selection and parameters, leaves the Alpha008 guard unchanged, and checkpoints GC heap Initialize return. It does not enable general dynamic executable allocation or managed invocation. CoreCLR may fail on a later guarded site. All host tests are host only; CI is not hardware evidence. See GC_AUDIT.md.
