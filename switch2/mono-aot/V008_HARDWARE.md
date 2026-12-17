# v0.0.8 user-reported hardware result (2026-12-17)
All three static modules registered successfully and + exited. No runtime init, assembly loading or managed invocation.
```text
Log: sdmc:/rimdroid-nx2-v008-00.txt
RimDroid-NX2 v0.0.8 AOT trampoline registration diagnostic
Source-rebuilt Mono .NET 9; NOT Unity Mono.
A: verify dependencies and register static AOT modules; +: exit
Full source allocator marker: 8
Runtime: 9.0.3.0 (42.42.42.42424)
SDK jitCreate: 0x0
JIT type=0 (expected staging 0)
SDK jitClose: 0x0
Dependency sdmc:/rimdroid-nx2-v008/config.ini: present
Dependency sdmc:/rimdroid-nx2-v008/Probe.dll: present
Dependency sdmc:/rimdroid-nx2-v008/lib_net9.0/System.Private.CoreLib.dll: present
Dependency sdmc:/rimdroid-nx2-v008/framework_net9.0/System.Runtime.dll: present
Dependency sdmc:/rimdroid-nx2-v008/etc/icudt77l.dat: present
Stage: dependency presence check PASS (not assembly load).
Stage: setting AOT+interpreter mode (no managed initialization).
Registering static AOT module System.Private.CoreLib.dll
Static module registration returned: System.Private.CoreLib.dll
Registering static AOT module System.Runtime.dll
Static module registration returned: System.Runtime.dll
Registering static AOT module Probe.dll
Static module registration returned: Probe.dll
Static AOT registration: PASS (not assembly load or execution).
MONO BLOCKED: AOT module load/complete trampoline coverage and safe runtime init remain unverified.
No managed code executed.
Press + to exit; use a fresh homebrew process before relaunch.
Diagnostics exit requested.
```
