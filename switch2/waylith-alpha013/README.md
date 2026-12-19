# Waylith Alpha013 | bounded ARM64 branch relocation

Based on Alpha012 534e9f7d. Its supplied device trace and matching ELF frames (return minus image base 0x8000000 minus four) are included. The first method's BRANCH26 relocation reached AllocJumpStubBlock and the MapRW guard while initializing a stub code header.

## Scope

The Alpha011 patch chain and Alpha012 first-method limits remain. The kaiHEN reservation grows by a single 4096-byte tail excluded from the loader heap. Only out-of-range ARM64 B/BL relocations in the first hot buffer use this private pool. Each gets one fresh 16-byte slot with the upstream emitBackToBackJump generator. The data-only ledger remains outside RX. No shared mutable stub headers or cross-method reuse. Invalid permissions, offsets, targets, repeats, capacity exhaustion and any unsupported writers fail closed. Each target must already have RX permissions outside the isolated reservation. Before method publication verify each branch, instruction pair and literal, publish the used contiguous stub prefix once, publish the method, then recheck the mapped bytes. The runtime is deliberately stopped before nibble-map publication, unwind registration or execution. No game or managed invocation. Static checks and host tests cannot establish on-device behavior.

References reviewed: pixelomer/dotnet-runtime 4a1e59e06fba330166a070eab784cc37a3232f6a vm/jitinterface.cpp (recordRelocation), vm/codeman.cpp (getNextJumpStub, AllocJumpStubBlock), vm/arm64/cgencpu.h (emitBackToBackJump), ouncebrew/kaihen libkaihen/JIT.md (staging and reader requirements), asuasu/dotnet-runtime-ounce 0dfb31460864ebe01dcb3bf4d242aa5153a818ee vm/jitinterface.cpp (comparison only).

## Installation

Place example/coreclr-host-probe.nro in /switch/waylith-alpha013/. Copy waylith-alpha013-fixtures/ and the matching waylith-alpha002-runtime/ under /switch/. Keep the ELF on your computer. Leave existing game input and previous NROs alone. Launch fresh and press Y after preflight. + cancels before startup. Return the final Alpha013 section of sdmc:/rimdroid-nx2-waylith.log including any native frames. Look for a nonzero verified BRANCH26 count, branch and jump stub RX readback PASS, first method bytes verified and the deliberate exit. Zero branches would leave the new path untested.
