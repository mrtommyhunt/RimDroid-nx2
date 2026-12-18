# Waylith Alpha006: immutable GC write-barrier startup

Runtime experiment, not a playable game. Target: user-owned Linux Steam RimWorld 1.7.5028 rev893, read only.

Install example/coreclr-host-probe.nro under /switch/waylith-alpha006/; copy new waylith-alpha006-fixtures and supplied waylith-alpha002-runtime folders into /switch/. Keep all old folders and game files, and sdmc:/rimdroid-nx2-waylith.log. ELF is for debugging only. Launch, wait for preflight, press Y once. Use a fresh homebrew process after exit/crash. Send new log section.

Alpha005 passed the actual CallCountingStub generator test and progressed through the nullptr CreateTemplate fallback. Verified ELF backtrace resolves next guard to InitThreadManager attempting to copy GC helper code. Alpha006 selects CoreCLR's existing no-copy configuration, verifies static RX helper selection, and logs whether InitThreadManager returns. All general executable Commit, MapRW, allocator-template guards remain. GC region-based or mutable write barrier requests fail closed. Original managed Answer still host-tested only; no managed invocation or game boot permitted. See WRITE_BARRIER_AUDIT.md and alpha005-backtrace.txt.
