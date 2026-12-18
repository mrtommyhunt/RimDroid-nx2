# Alpha007 hardware evidence
User-provided log, timestamp 1797614818. This record preserves the relevant exact startup tail and summarizes the preceding regression lines; not a new hardware run.

Preflights reported PASS: PAL reserve/fixed commit/RW readback/same-permission/whole unmap, rejection of RX mutation/partial unmap/writable alias/generic RX/file-map, mixed image RX/R/RW with native 42/43, native thread stack bounds/disjoint/join/priority checks, owned assembly and descriptor snapshots (checksum/padding, offset and lifetime/read-only protection checks), owned page RW->NONE->RW and cross-core native RX fixture, source-built CoreLib and Probe DLL checksums and mapping (data only), native pause/context/resume/join, user game input headers/presence, actual registry rendezvous and exact staged native JIT fixture 42/43. No game or managed execution.

Exact supplied startup tail (escaped line breaks normalized):

```
ALPHA STAGE: awaiting user opt-in for guarded coreclr_initialize
ALPHA STAGE: entering guarded coreclr_initialize; general executable allocation remains blocked
ALPHA STAGE: host property conversion
ALPHA STAGE: host PAL initialization
StackReservation size=1073741824 result=0x5f96e4e000
StackReservation size=135168 result=0x5f7b363000
StackReservation size=1576960 result=0x5f858f9000
ALPHA STAGE: host CreateObject
ALPHA STAGE: host Start / EEStartup
ALPHA STAGE: EE executable allocator
ALPHA STAGE: EE thread infrastructure
ALPHA STAGE: EE call-counting stub configuration
ALPHA STAGE: actual CallCountingStub generator: begin isolated 16 KiB RX / 16 KiB RW publication
ALPHA STAGE: actual CallCountingStub generator image PASS; no thunk invoked or retained
ALPHA STAGE: CreateTemplate: upstream null fallback; no mapping or code generation
ALPHA STAGE: EE thread manager
ALPHA STAGE: EE thread manager: immutable upstream write-barrier mode
ALPHA STAGE: EE static barrier selection PASS (RX only; not GC semantics)
ALPHA STAGE: EE thread manager: stack guarantee / thread store
ALPHA STAGE: EE thread manager returned PASS
ALPHA STAGE: EE stack cookie: dedicated non-executable page
ALPHA STAGE: GS cookie page: query rc=0x0 type=0x9 perm=0x3 attr=0x0
ALPHA STAGE: GS cookie page RW->R rc=0x0; read-only readback=PASS
ALPHA STAGE: EE stack cookie initialized and sealed RO PASS
ALPHA STAGE: EE stub precode
ALPHA STAGE: actual StubPrecode generator: begin isolated 16 KiB RX / 16 KiB RW publication
ALPHA STAGE: actual StubPrecode generator image PASS; no thunk invoked or retained
ALPHA STAGE: CreateTemplate: upstream null fallback; no mapping or code generation
ALPHA STAGE: EE FixupPrecode configuration (address-dependent data generator not tested)
ALPHA STAGE: CreateTemplate: upstream null fallback; no mapping or code generation
ALPHA STAGE: EE GC initialization
NATIVE: GCReserve size=65536 align=65536 flags=0 node=65535
ALPHA STAGE: EE SystemDomain attach
Actual coreclr_initialize HRESULT=0x8007000e host=0x0 domain=0
ALPHA END: CoreCLR init failed; no managed invocation
Diagnostics exit requested
```
