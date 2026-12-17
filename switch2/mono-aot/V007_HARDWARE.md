# v0.0.7 hardware evidence (user supplied)
CI run 50060606222 succeeded on latest attempt, commit efb7263e966d75b84885a8f5a1555247228d2912, hardware artifact 17119644363. Full runtime artifact 17121685436. Compiler/relocation link and checksums passed, host managed Answer=42. Earlier retry had SDK HTTP403 and first build C23 atomic initializer failure, subsequently corrected. No managed execution on hardware.
```
Log: sdmc:/rimdroid-nx2-v007-00.txt
RimDroid-NX2 v0.0.7 cross-thread publication diagnostic
Source-rebuilt Mono .NET 9; NOT Unity Mono.
A: bounded cross-core native reader test; +: exit
Full source allocator marker: 7
Runtime: 9.0.3.0 (42.42.42.42424)
SDK jitCreate: 0x0
JIT type=0 (expected staging 0)
SDK jitClose: 0x0
Dependency sdmc:/rimdroid-nx2-v007/config.ini: present
Dependency sdmc:/rimdroid-nx2-v007/Probe.dll: present
Dependency sdmc:/rimdroid-nx2-v007/lib_net9.0/System.Private.CoreLib.dll: present
Dependency sdmc:/rimdroid-nx2-v007/framework_net9.0/System.Runtime.dll: present
Dependency sdmc:/rimdroid-nx2-v007/etc/icudt77l.dat: present
Stage: dependency presence check PASS (not assembly load).
Publisher original affinity: rc=0x0 mask=0x1 preferred=0 core=0
Process allowed cores: rc=0x0 mask=0x3f
Pin publisher core 0: 0x0
Actual Mono allocator create PASS
Reader create core 1: 0x0
Pin reader core 1: 0x0
Reader start: 0x0
Reader unpublished range rejected: -3 (expected -3)
Exact range publication on core 0: 0
Reader lease / invalidate: 0 on core 1
Publish with live reader rejected: -5 (expected -5)
Close with live reader rejected: -5 (expected -5)
Allowing pinned reader to call known native RX fixture
Native reader returned 17 (expected 17), lease release 0
Reader joined: 0x0
Reader thread close: 0x0
Published range overwrite rejected: -3 (expected -3)
Mapping close after join: 0
Publisher affinity restored: 0x0
Restored affinity verification: rc=0x0 mask=0x1 preferred=0
Cross-thread NATIVE diagnostic: PASS
MONO BLOCKED: Mono-wide reader entry coverage and mapping lifetime remain unaudited.
No managed code executed.
Press + to exit; use a fresh homebrew process before relaunch.
Diagnostics exit requested.
```
