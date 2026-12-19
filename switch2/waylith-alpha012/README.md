# Waylith Alpha012 | first RyuJIT emission diagnostic

Alpha011 log and ELF frames are archived here. Addresses use return minus 0x8000000 image base minus four bytes. The frames identify LoaderCodeHeap::CreateCodeHeap during CEEJitInfo::allocMem. The pinned ARM64 path allocates a 16-byte exception jump before the first method.

## Safety and limits

Only one unconstrained, noncollectible native LoaderCodeHeap gets a kaiHEN Jit reservation (4 MiB maximum). A logical commit advances a page-aligned contiguous limit inside that existing RX mapping. No ordinary PAL memory is promoted. The image stays pinned until process exit. The original global Commit, MapRW and template guards are unchanged.

The existing ARM64 emitJump generator writes into aligned scratch. Verify both instructions and the literal address against ProcessCLRException before publishing all 16 bytes. The first normal JIT allocation uses a separate zero-initialized buffer for header and method. WriteCodeBytes publishes only that allocation and checks RX bytes. No rounded mapping cache release, live patching, second method, branch stub support or cross-thread entry. Stop before the nibble map and unwind registration. No managed call, successful coreclr_initialize or game startup is claimed. The tests on CI exercise bounds and original host fixtures only.

References reviewed for design include pixelomer/dotnet-runtime 4a1e59e06fba330166a070eab784cc37a3232f6a (vm/codeman.cpp, vm/arm64/cgencpu.h, vm/jitinterface.cpp), ouncebrew/kaihen libkaihen/JIT.md and asuasu/dotnet-runtime-ounce 0dfb31460864ebe01dcb3bf4d242aa5153a818ee (shared mapping release issue). No port code imported.

## Hardware

Extract example/coreclr-host-probe.nro to /switch/waylith-alpha012/ and copy waylith-alpha012-fixtures/ and the matching waylith-alpha002-runtime/ to /switch/. Retain previous builds. ELF stays on host. Launch fresh and press Y after preflight. + cancels before startup. A successful diagnostic ends deliberately after the first method readback, before managed invocation. Send the last Alpha012 boot in sdmc:/rimdroid-nx2-waylith.log including any frames. No game files need changes.
