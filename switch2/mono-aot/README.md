# RimDroid-NX2 v0.0.12 — GC and threading isolation
Modern .NET 9 Mono, not Unity Mono/RimWorld. Source-built runtime, all previous branches/builds retained. Static-only guards unchanged (no dynamic executable allocation, publication, write aliases or live patch). The one specialized data-only GC helper path uses actual checked permission SVC calls and fails closed if unsupported.

## Hardware
Extract the entire CI artifact `rimdroid-nx2-v012-mono-aot` onto SD root; verify SHA256SUMS. Keep prior v011 intact. Launch with same full-memory kaiHEN homebrew. Left/Right selects a test, A runs once, + exits. Relaunch in a fresh process for each test. Collect/Threading may fail or crash; save complete logs and do not retry endlessly.
Recommended order: Answer, Allocation, Exceptions, Generics, Reflection, Interop, NativeThread, Attach, AttachedInvoke, DelegateOnly, ThreadConstruct, Collect, CollectRepeated, Threading.
- Original six genuine regression probes remain. Threading still uses bounded Join; added stage breadcrumbs.
- NativeThread: native pthread create/finite worker/join (NOT managed). Attach: native worker attach/detach (NOT managed invocation). AttachedInvoke: checked original Ping on attached worker, boxed Int32 42 required. ThreadConstruct: managed construction only; DelegateOnly: single managed delegate invoke. Threading: actual managed Thread.Start/Join, logs worker entry/exit.
- Collect: original bounded 128 KiB allocation + GC; CollectRepeated: four bounded collections, retained object verified. GC helper allocation, caller address, range, flags, memory type, permissions, SVC result and post-query are logged. Failed SVC or query is a blocker, never a pass. Generic mprotect remains guarded; no claim of cross-core barrier correctness absent hardware and SDK evidence.
- Additional exact static AOT modules System.Threading.dll and System.Threading.Thread.dll (facades; registration is not proof of thread startup). Other assemblies remain metadata-only. Trampoline lookup and resolved address logging isolates crash.
- Native worker completion poll bounded; on timeout or uncertain join abort without cleanup. No second init.
- Actual hardware results only from user logs; host mock memory policy tests do not validate real kernel behavior; host managed results are not hardware.
 
Independent source compiler diagnosis: latest v011 source cross-compiler built but aborted at CoreLib loading. v012 puts exact SDK CoreLib and System.Runtime in local compiler working directory and logs assembly loading. Separate diagnostic job; pinned SDK compiler + audited name-table repair still used for NRO. See TASK17_CORRECTIONS.md for independent Unity source verification and research limitations. No proprietary binaries.
