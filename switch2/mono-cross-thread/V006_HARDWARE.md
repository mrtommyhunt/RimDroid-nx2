# User-supplied v0.0.6 hardware evidence
Tested commit 4c87da77e22c0df2aeaa69fc9023bcc99f3d9104, Actions run 49936785622, artifact 17062494903. CI: native source rebuild and link passed, C# host Answer=42, package checks passed.
```
Log: sdmc:/rimdroid-nx2-v006-00.txt
RimDroid-NX2 v0.0.6 Mono interpreter preflight
Source-rebuilt Mono .NET 9; NOT Unity Mono.
A: preflight runtime / attempt if safety gate passes; +: exit
Full source allocator marker: 6
Runtime: 9.0.3.0 (42.42.42.42424)
SDK jitCreate: 0x0
JIT type=0 (expected staging 0)
SDK jitClose: 0x0
Dependency sdmc:/rimdroid-nx2-v006/config.ini: present
Dependency sdmc:/rimdroid-nx2-v006/Probe.dll: present
Dependency sdmc:/rimdroid-nx2-v006/lib_net9.0/System.Private.CoreLib.dll: present
Dependency sdmc:/rimdroid-nx2-v006/framework_net9.0/System.Runtime.dll: present
Dependency sdmc:/rimdroid-nx2-v006/etc/icudt77l.dat: present
Stage: dependency presence check PASS (not assembly load).
MONO BLOCKED: reader-side cache synchronization and live mapping lifetime remain unaudited.
No managed code executed.
Press + to exit; use a fresh homebrew process before relaunch.
Diagnostics exit requested.
```
All intended hardware preflight checks passed; no actual Mono initialization or managed execution.
