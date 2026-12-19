# Waylith Alpha014 | CoreCLR first-method registration diagnostic

Based on Alpha013 1d617f24. The attached hardware run verified seven relocations, 112 stub bytes and a 324-byte method allocation. Alpha014 retains the one-method reservation, bounds checks, immutable executable mappings, crash journal and read-only game input.

## What changed

The pinned CoreCLR WriteCodeBytes path now returns after verified publication. Before NibbleMapSet the harness checks the MethodDesc and GC info pointers, record counts, ARM64 unpacked XDATA lengths, executable ranges and trailing personality words. It looks up the entry via EECodeGenManager::FindMethodCode after registration and again after the runtime cache flush. The upstream UnwindInfoTable::PublishUnwindInfoForMethod hook is empty on this target (vm/codeman.cpp). These checks do not demonstrate actual exception handling or GC.

A native reader acquires the publication state, pins itself in turn to each allowed core, invalidates the exact instruction ranges, and compares the personality jump, method and stubs with retained source bytes. The publisher joins it before returning from the JIT worker. A successful run exits just before jitInfo.PublishFinalCodeAddress. A native reader cannot establish synchronization for every runtime thread. Managed invocation, method reuse and additional compiler threads remain gated. No game execution.

## Device

Place example/coreclr-host-probe.nro under /switch/waylith-alpha014/ and copy waylith-alpha014-fixtures/ and the matching waylith-alpha002-runtime/ under /switch/. Leave the ELF on the host and keep older NROs and game files. Launch fresh and press Y after preflight. + cancels before initialization. Send the final Alpha014 boot from sdmc:/rimdroid-nx2-waylith.log including any native frames. Look for method lookup and ARM64 unwind layout PASS, matching core masks, and the JIT worker return checkpoint. An intentional exit before invocation is expected.
