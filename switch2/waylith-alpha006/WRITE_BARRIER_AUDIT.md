# Alpha006 write-barrier audit

## Evidence
Parent Alpha005 84dc949046a3503366f0c028eb8adb62a54493db; artifact 17230615550 (run 50301181904), ZIP SHA256 e6c7bfa4eee821a8802a4e5ca21cd5a0e88d7853046b7dead96dd80efd042119; verified manifest (37 entries) and ELF AArch64 PIE. Hardware log supplied by user: 1797600423. All preflights pass, actual CallCountingStub image passes, CreateTemplate returns null, then explicit executable Commit guard fires. The continuous log includes previous Alpha004 recovery and is archived verbatim. The verified Alpha005 ELF resolves return PCs after subtracting 0x8000000 and 4:
- 0x81b5384: ExecutableAllocator::Commit (executableallocator.cpp:502)
- 0x80ad120: InitThreadManager() (threads.cpp:1105)
- 0x819cf98: EEStartupHelper (ceemain.cpp:697)
- 0x819dbbc: EEStartup
- 0x819dddc: EnsureEEStarted
- 0x801a6a4: CorHost2::Start
- 0x8005d3c: coreclr_initialize
These are intentional abort frames, not evidence of an accidental executable fault.

## Source audit
Pinned pixelomer/dotnet-runtime 4a1e59e06fba330166a070eab784cc37a3232f6a (MIT). SDK pin unchanged. 
- threads.cpp InitThreadManager allocates and commits a mutable copy of JIT_PatchedCodeStart..Last only when IsWriteBarrierCopyEnabled(). That branch also sets copied GC helper entry points and ARM64 JIT_WriteBarrier_Table_Loc. No generic Commit/MapRW permission is necessary if the documented non-copying mode is used.
- inc/clrconfigvalues.h UNSUPPORTED_UseGCWriteBarrierCopy documents 0 as the non-mutating path. eeconfig.cpp normally reads the config (default 1); on target ARM64 libnx this diagnostic fixes it to false. Native upstream branch sets JIT_WriteBarrier_Loc to RhpAssignRef and table-copy pointer NULL. Do not modify the copy branch, fake allocation, or return success from a failed memory operation.
- runtime/arm64/WriteBarriers.S prelinked RhpAssignRef standard ABI delegates to RhpAssignRefArm64; checked/byref helpers also have prelinked ARM64 entries. These load GC data globals (heap bounds, ephemeral bounds, card table), not patched code constants. inc/jithelpers.h declares the upstream default helper table. VM arm64/asmhelpers.S callable wrapper sets x14/x15 and branches via JIT_WriteBarrier_Loc, preserving x0/x1. This is source evidence, not managed execution proof. 
- writebarriermanager.cpp StompWriteBarrierEphemeral/Resize and write-watch switches return SWB_PASS when no-copy is selected; FlushWriteBarrierInstructionCache is conditional. Initialize computes locations/validates structure; no new executable copy. Guarded ExecutableWriterHolder / MapRW remains in place for unexpected mutation.
- gcenv.ee.cpp StompWriteBarrier publishes data globals; arm64 uses FlushProcessWriteBuffers in non-suspended resize path. gc/gc.cpp region_write_barrier_settings selects region bit/byte semantics by default (when USE_REGIONS). The classic prelinked barrier does not use a region-generation map, so Alpha006 stops before any region-based or mutable StompWriteBarrier request. Do not treat this as full managed GC compatibility; audit allocation modes, region semantics, GC rendezvous, helper ABI, exception unwinding, and real managed references before releasing the gate.
- Inspect actual selected pointer after original no-copy branch: no copied barrier, no table copy, expected RhpAssignRef identity, alignment, RX permission via existing svcQueryMemory. No code invocation, new executable allocation, arbitrary mapping, or helper pointer escapes. Log selection and thread manager return. The image-generation probes and general commit/map guards from Alpha005 are unchanged. CoreCLR initialize is real and opt-in, managed invocation remains blocked even if initialization returns.
- Retain versioned fixture directory, SD journal, prior builds; no game files changed and no proprietary binaries.

## Validation
Local exact anchor application against fetched pinned threads.cpp, eeconfig.cpp and gcenv.ee.cpp plus retained Alpha005-adapted sources and verified artifact host snapshot passed. Parent adapter invocation and git diff check were mocked only in local anchor harness; full GitHub build applies both adapters from clean pinned source and checks actual git diff. CI validates required linked RX helper symbols, prior artifact checksums and backtrace; host-only original C# tests must not be conflated with Switch 2 managed results. No Switch 2 test of Alpha006 yet.