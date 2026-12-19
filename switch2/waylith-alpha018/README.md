# Waylith Alpha018

Switch 2 CoreCLR diagnostic. Alpha017 hardware log records a successful coreclr_initialize with domain 1. Alpha018 uses the host and domain returned by that call for one coreclr_execute_assembly attempt. It never launches the game.

## Installation

Copy example/coreclr-host-probe.nro into sdmc:/switch/waylith-alpha018/. Copy waylith-alpha018-runtime/ and waylith-alpha018-fixtures/ into sdmc:/switch/ as siblings. Retain the ELF on the computer. Leave older folders intact. The 4608-byte alpha002 Probe exercises collection and exceptions and is incompatible with this test.

Launch fresh and press Y for guarded execution or + to cancel. Send the latest Alpha018 boot from sdmc:/rimdroid-nx2-waylith.log including any crash frames.

## Evidence and limits

The pinned pixelomer/dotnet-runtime 4a1e59e06fba330166a070eab784cc37a3232f6a exports.cpp forwards the host call to CorHost2::ExecuteAssembly in vm/corhost.cpp. Check the HRESULT and the separate managed exit value. The deterministic 4096-byte Probe compiled against the matching CoreLib has entry MethodDef 2 calling MethodDef 1 which returns 42. Inlining may eliminate separate Answer compilation.

The PAL snapshot and the loaded flat image must match the expected digest. Only the verified module and its two tokens supplement the CoreLib JIT policy during a single pinned execution window. The method ledger is bounded at 96 entries with unchanged RX heap and jump pool limits. Other modules, writable or converted images, additional heaps, unsupported patching and foreign managed entry remain blocked. Process exit retains live mappings until teardown. No shutdown, general GC or game compatibility claim.

Look for CoreCLR: managed Probe.Main returned 42 PASS. CI checks host logic, the packaged DLL, linked markers and ELF. Only hardware can confirm the managed run.
