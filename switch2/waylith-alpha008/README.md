# Waylith Alpha008 — guarded loader reservation and OOM diagnostics

Runtime experiment only; no playable game and no managed invocation. Target is the user's own Linux Steam RimWorld 1.7.5028 rev893. No game files bundled or changed.

Install example/coreclr-host-probe.nro in /switch/waylith-alpha008/. Copy waylith-alpha008-fixtures/ and supplied waylith-alpha002-runtime/ into /switch/ (keep the same names). ELF is debug-only. Keep older builds, game input and sdmc:/rimdroid-nx2-waylith.log intact. Launch, wait for regressions, press Y once to attempt coreclr_initialize, or + to exit. Send the new appended boot section including any crash tail. Relaunch only in a fresh process.

The test retains Alpha007's exact source-built data checks, static barrier checks, cookie isolation, registry and staging probes, and fail-closed executable guards. Alpha008 accepts only the anonymous reserve-only NOACCESS placement hint and adds an actual PAL regression during runtime allocator fallback. It records GC reserve result, loader heap reserve/commit failure, SystemDomain/AppDomain, binder, delegate, execution manager and JIT host milestones. If a guard trips, retain the log; do not bypass it. No claim of hardware success before the returned log.

See STARTUP_AUDIT.md, ALPHA007_HARDWARE.md, RESEARCH_SUMMARY.md. CI-host C# results are not Switch 2 execution.
