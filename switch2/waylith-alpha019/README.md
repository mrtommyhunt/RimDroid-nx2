# Waylith Alpha019

This is an isolated .NET 10 ARM64 compatibility diagnostic. Alpha018 hardware ran Probe.Main with exit 42, 38 methods and 212 jump stubs. See ALPHA018_HARDWARE.txt.

## Installation

Place example/coreclr-host-probe.nro inside sdmc:/switch/waylith-alpha019/. Place waylith-alpha019-runtime/ and waylith-alpha019-fixtures/ directly under sdmc:/switch/. Keep the matching ELF on the computer. Leave the earlier versions and game files untouched.

Launch fresh for each case. Select with Left/Right and press Y once or + to cancel. Test Probe first, then Allocation, Generics, Dependency, Reflection, Interop, Exceptions and Collect. Each attempt appends to sdmc:/rimdroid-nx2-waylith.log. Save the entire boot section even if it ends abruptly. The selected case must return HRESULT zero and exit 42 with its own Main seen. A stage marker alone is insufficient.

## Coverage

Each new executable is compiled against the pinned CoreLib. Allocation checks an array checksum. Collect roots a young array across a generation-zero collection and checks CollectionCount. Exceptions catches a typed throw. Generics uses value and reference types. Reflection invokes a method and unboxes its return. Dependency requires a separately verified Helper.dll method. Interop requires the exact linked Rd19Add callback with checked arguments. CI separately runs each on the Linux host using a test-only shared library for interop. No Linux shared object is included in the package.

The original code heap limit, pinned owner, exact publication, unwind, cache and permission checks remain. Ledger capacity is 192 methods and jump storage is 1024 slots. No additional heap, dynamic module loader, game execution or general runtime shutdown is enabled. Native import override is enabled only in the Interop case. A case may stop at a guard or crash on hardware. Host results do not establish device behavior.

## References

The pinned pixelomer/dotnet-runtime 4a1e59e06fba330166a070eab784cc37a3232f6a libnx profile supports resident native imports. The upstream libnx host passes PINVOKE_OVERRIDE as a decimal callback address. GC.CollectionCount documents the per-generation counter at https://learn.microsoft.com/en-us/dotnet/api/system.gc.collectioncount?view=net-10.0 .

Graphics follow-up is separate. Verify a live surface with vkGetPhysicalDeviceSurfaceSupportKHR for each graphics/present queue family, enumerate formats and modes, then acquire, clear and present a swapchain image. Extension enumeration and GPU buffer readback alone cannot demonstrate presentation. See https://docs.vulkan.org/refpages/latest/refpages/source/vkGetPhysicalDeviceSurfaceSupportKHR.html .
