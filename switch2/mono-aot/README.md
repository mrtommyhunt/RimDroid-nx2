# RimDroid-NX2 v0.0.11 — managed compatibility diagnostic
This is an original diagnostic, not RimWorld or Unity. It links the fully source-built modern Mono .NET 9 runtime (pinned exelix11 source), retaining v010 static-only allocation/publication/live-patch guards. All previous branches and their artifacts remain separate.

## Hardware test
Extract the whole GitHub Actions artifact **rimdroid-nx2-v011-mono-aot** to the SD root; keep both the `switch/` NRO and `rimdroid-nx2-v011/` directory (including both assemblies, framework, core library, ICU, config) together. Verify SHA256SUMS before copying. Launch through full-memory homebrew with kaiHEN staging backend. Do not use an applet-mode launch. A saved SD log is mandatory. Launch the v011 NRO. Left/Right selects one test; A runs it once; + exits. Relaunch in a fresh process for each test, starting with Answer. The expected **actual managed** result is boxed Int32 42. Answer must show repaired normal name resolution, no direct token fallback. Other tests may stop at a static-only guard or missing AOT trampoline; that is a real blocker, not a pass. Save full logs even on abort or crash; do not continually retry a failed test.
 
| Test | Bounded operation |
| --- | --- |
| Answer | original Probe.dll, checked name resolution |
| Allocation | small managed array and string |
| Collect | 128 x 1 KiB allocations, explicit collection, surviving object |
| Exceptions | managed exception throw/catch |
| Generics | generic identity with int and string |
| Reflection | managed method reflection and invocation |
| Interop | P/Invoke one allowlisted original C addition routine, managed result 42 |
| Threading | one managed thread finite arithmetic, atomic result, two-second Join; failure aborts without cleanup if thread state uncertain |

Host tests execute on .NET 9 and verify original test behavior only; hardware tests are required. CI produces evidence for exact metadata, AArch64 AOT objects, relocation auditing, checksums and full source runtime build. All dynamically allocated/published/patched executable paths remain blocked. Do not weaken guards for any failing test.

## Name table
Pinned SDK cross compiler emits AOT objects. The metadata-only repair uses the actual assembly MVID, top-level TypeDef namespaces/names, exact runtime hash and bounded chains. Objects with complete valid top-level coverage remain untouched. For incomplete tables, append a new non-executable read-only table; verify the original bytes remain identical except the section location/size, symbol offset and one checked ABS64 relocation of the pinned module info field. Audit all reachable entries against metadata. No changes to IL, executable code, other relocation entries or runtime safety behavior. Probe normal lookup must succeed; fallback is removed. A separate source rebuild experiment logs the original MonoError and tests source-level fix; do not infer error text if that job cannot build.
 
The supplied Task 16 research is archived unchanged; see TASK16_CORRECTIONS.md for independent evidence and caveats. No game or Unity proprietary binaries included. Original code GPL-3.0-or-later, upstream licenses and notices included with distribution. Unity Mono migration remains a separate task.
