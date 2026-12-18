# Waylith Alpha005: actual interleaved template generator validation

Not a playable game. User-owned Linux RimWorld 1.7.5028 rev893 remains read-only.

Install example/coreclr-host-probe.nro in /switch/waylith-alpha005/; copy the **new** waylith-alpha005-fixtures folder into /switch/ (do not replace waylith-v009), and copy supplied waylith-alpha002-runtime into /switch/ if absent or mismatched. Keep waylith-game and the continuous sdmc:/rimdroid-nx2-waylith.log. Launch, wait for preflight, press Y once. If exited or crashed, use a fresh process. ELF is debug-only.

Alpha004 reached real EEStartup and intentionally stopped at CreateTemplate. Pinned Horizon CreateTemplate returns NULL by design, allocating nothing. Alpha005 permits only that verified fallback, and tests actual ARM64 CallCountingStub and StubPrecode code generators in isolated owned 16KiB RX / 16KiB RW images using kaiHEN. Does not execute those thunks or expose their pointers to VM; FixupPrecode has an address-dependent data generator still untested. All executable Commit, MapRW, AllocateThunksFromTemplate, and existing PAL guards remain. CoreCLR startup may hit the next guard; no managed invocation until publication/reader/lifetime requirements are proven. The original Answer fixture remains host-only tested and target-compiled.

See TEMPLATE_AUDIT.md and alpha004-backtrace.txt in CI artifact. Backtrace resolution uses verified Alpha004 ELF; candidate raw/rebased addresses supplied, not all necessarily valid. New fixture folder prevents overwriting prior version's exact fixture. Both user logs archived under evidence; no proprietary files included.
