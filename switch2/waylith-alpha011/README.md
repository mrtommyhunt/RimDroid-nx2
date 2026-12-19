# Waylith Alpha011 | CoreCLR diagnostic

Based on Alpha010 (7763c343) with the same Alpha009 patch chain. ARM64 release only.
FixupPrecode configuration identity, generators and ABI must match. Generate the upstream self-targets on the staging pair, validate every pointer, unused field and trailing byte, and relocate targets to the reserved RX addresses before image mapping. Compare the complete mapped pair to staging and verify RX/RW permissions before range registration. Leave MethodDesc, thunk and ordered target publication to upstream Init. The eight process-lifetime banks are shared with StubPrecode. General executable commits remain guarded. No game execution.

The host test exercises the rebasing helper with synthetic data. Device startup, managed execution and GC correctness require separate evidence.

Copy example/coreclr-host-probe.nro into /switch/waylith-alpha011/ and both waylith-alpha011-fixtures/ and waylith-alpha002-runtime/ into /switch/ using matching files from this run. Keep previous builds and game input unchanged. Launch fresh, press Y after preflight, send the final Alpha011 boot section of sdmc:/rimdroid-nx2-waylith.log including any native frames. + exits before initialization. ELF stays on the host.
