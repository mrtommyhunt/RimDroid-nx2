# Waylith Alpha007 — dedicated GS cookie page

Runtime experiment, not a playable game. Target stays user-owned Linux Steam RimWorld 1.7.5028 rev893 (read-only).

Install example/coreclr-host-probe.nro in /switch/waylith-alpha007/, copy new waylith-alpha007-fixtures and supplied waylith-alpha002-runtime into /switch/. Keep old builds, game files and sdmc:/rimdroid-nx2-waylith.log. ELF is debug-only. Launch, wait for preflight, press Y once, send latest log. Use a fresh process after exit.

Alpha006 hardware passed InitThreadManager but stopped trying to protect the shared read-only s_gsCookie page. Alpha007 isolates that actual cookie in a dedicated data page, uses SDK cryptographic randomness, seals it read-only and validates permissions. The generic memory guards are unchanged. If this specific permission transition fails, exit rather than weaken protection. If it succeeds, continue real CoreCLR startup until the next guarded boundary. No managed/game invocation. See COOKIE_AUDIT.md, cookie-layout.txt and alpha006-cookie-address.txt. Host tests are not hardware managed execution.
