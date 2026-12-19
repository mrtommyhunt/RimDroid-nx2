# Waylith Alpha015 | bounded CoreLib startup attempt

Built from the Alpha014 branch at c0e37527. The supplied Alpha014 hardware log shows the verified JIT worker return for token 0x06000acd, 292 hot bytes, seven stubs, 24 unwind bytes and reader mask 0x3f. It stopped before managed invocation.

## Scope

The host pins its startup thread before coreclr_initialize. Only the original CorHost2::CreateAppDomainWithManager setup.Call(args) window may use the instrumented CallDescrWorkerWithHandler and PreStubWorker transitions. Foreign transitions through these paths abort. The first compilation must be the checked CoreLib AppContext.Setup token. The compiler may append up to 32 non-dynamic CoreLib methods in one owned heap, sharing 256 single-use BRANCH26 slots. Previously committed ranges stay immutable and process-owned. Unsupported code writers and general executable mappings remain blocked.

For every method retain Alpha014 registration, unwind layout and reader checks. After join the pinned owner invalidates the verified ranges before handing the entry back to the runtime. Prestub return checks ownership, RX permission and exact registered starts inside the JIT reservation. Static dispatch targets may be outside that reservation. This is limited to startup. There is no general cross-thread execution guarantee, OS exception-unwind validation or full GC certification. Hardware testing is pending and the process may abort or crash. No game assemblies are invoked.

## Hardware

Extract example/coreclr-host-probe.nro into /switch/waylith-alpha015/. Copy the matching waylith-alpha015-fixtures/ and waylith-alpha002-runtime/ into /switch/. Retain prior NROs, logs and game files. Leave the ELF on your computer. Launch in a fresh process. Press Y after preflight for the guarded attempt or + to exit before startup.

Return the last Alpha015 section of sdmc:/rimdroid-nx2-waylith.log including any native frames. Only "CoreCLR: managed AppContext.Setup returned PASS" confirms the original call returned after verified compilation. The process deliberately exits there. Compilation, the dispatch checkpoint or a second method alone cannot demonstrate a successful return. This build does not attempt Probe.Answer, complete coreclr_initialize or launch the game.
