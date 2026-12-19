# Waylith Alpha016

Switch 2 CoreCLR diagnostic for the Linux 1.7.5028 rev893 compatibility project. No game launch or bundled game files.

Alpha015 reached AppContext.Setup and stopped on a guarded MapRW request from the virtual call lookup stub generator. See ALPHA015_HARDWARE.txt and ALPHA015_FRAMES.txt. The frame lookup uses the matching ELF and subtracts the image base and one instruction from return PCs. Dynamic addresses outside the image are unresolved.

Alpha016 enables upstream cached interface dispatch for the pinned libnx ARM64 build and selects it during EE configuration. This tests whether existing static helpers and writable dispatch cells avoid the lookup stub allocation. It retains the executable writer restrictions, publication ledger, reader checks and startup stop point. The atomic probe checks CAS128 success and mismatch readback on an aligned local pair. This does not establish concurrent correctness. Cell initialization checks the static helper and permissions. Slow resolution uses the existing dispatch guard. Other executable allocation requests may still stop startup.

## Hardware test

1. Keep previous builds. Copy example/coreclr-host-probe.nro into sdmc:/switch/waylith-alpha016/ and copy waylith-alpha016-fixtures/ and waylith-alpha002-runtime/ directly under sdmc:/switch/. Keep the ELF on the computer. Leave existing game files in place.
2. Launch in a fresh process. Use Y for the guarded startup test and + to cancel at the prompt.
3. Save the latest Alpha016 boot section from sdmc:/rimdroid-nx2-waylith.log including any native frames. Look for CID selection, atomic readback, the initial cell and slow resolver. A missing marker alone does not identify a fault.
4. The intended stopping point is CoreCLR: managed AppContext.Setup returned PASS. It does not establish complete coreclr_initialize, managed game execution or menu rendering.
