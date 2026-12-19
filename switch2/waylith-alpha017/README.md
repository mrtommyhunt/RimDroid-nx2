# Waylith Alpha017

CoreCLR initialization diagnostic for Switch 2. Alpha016 hardware evidence in ALPHA016_HARDWARE.txt records managed AppContext.Setup returning with 27 methods and 135 stubs before an intentional process exit.

The pinned pixelomer/dotnet-runtime revision 4a1e59e06fba330166a070eab784cc37a3232f6a implements CorHost2::CreateAppDomainWithManager in src/coreclr/vm/corhost.cpp and publishes the host on success in src/coreclr/dlls/mscoree/exports.cpp. See docs/workflow/libnx-supported-profile.md for the matching CoreLib requirement.

Alpha017 returns to the original native property and binder code after closing the CoreLib-only managed window. The pinned thread, code ledger, memory guards and cached dispatch checks remain active. Additional guarded managed transitions outside Setup still fail closed. Success requires ordered Setup return, directory setup, binding path entry and return, domain assignment, HRESULT zero, a host handle and the same nonzero domain. Process exit preserves mappings until teardown. Runtime shutdown, application assembly loading, general JIT and game execution are outside this test.

## Test

Copy example/coreclr-host-probe.nro to sdmc:/switch/waylith-alpha017/ and the folders waylith-alpha017-fixtures/ and waylith-alpha002-runtime/ directly under sdmc:/switch/. Keep the ELF on the computer. Leave game files unchanged. Launch in a fresh process and press Y at the prompt or + to cancel.

Send the newest Alpha017 section from sdmc:/rimdroid-nx2-waylith.log including native frames on failure. Look for CoreCLR: verified coreclr_initialize return PASS and an intentional stop before Probe. CI checks build integrity and host logic only.
