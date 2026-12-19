# Waylith Alpha020

Two independent hardware diagnostics. No game code, assets or engine launch.

## Installation and test

Place example/coreclr-host-probe.nro and waylith-display.nro inside sdmc:/switch/waylith-alpha020/. Copy both waylith-alpha020-runtime/ and waylith-alpha020-fixtures/ directly under sdmc:/switch/. Keep both ELF files on the host. Old folders can remain in place.

1. Launch waylith-display.nro from a fresh process. It automatically attempts a single native Vulkan frame with cyan, navy and orange vertical bands for about five seconds and exits. Record whether the bands actually appeared. An accepted present does not prove visibility.
2. Launch coreclr-host-probe.nro. Select Exceptions with Left/Right and press Y once. Look for the static shuffle marker and a managed exit of 42. Other layouts or subsequent runtime requests may still abort.
3. Relaunch separately for Probe, Allocation, Collect, Generics, Reflection, Dependency and Interop. Use + to cancel at the menu. Send the latest sections of sdmc:/rimdroid-nx2-waylith.log including crash frames.

## Design

Alpha019 passed seven cases on device. See ALPHA019_HARDWARE.txt and ALPHA019_FRAMES.txt. The exception case stopped during delegate constructor optimization, before the catch was verified. Pinned pixelomer/dotnet-runtime 4a1e59e06fba330166a070eab784cc37a3232f6a vm/comdelegate.cpp SetupShuffleThunk calls the executable stub cache. The ARM64 emitter in vm/arm64/stubs.cpp uses the delegate auxiliary entry and x11 cell address. Alpha020 selects one of eight statically linked tail calls only for an exact ordered shift of zero through seven integer registers with a zero-delta terminator and verified field offset. Other patterns, collectible allocators and special return-buffer layouts fail closed. The external Stub overload in vm/stublink.cpp stores the prelinked entry in data. CoreCLR retains its own cache and reference handling. No permission change, executable heap commit or alias added.

OunceVK 20261123.1 switch2/README.md documents nwindowGetDefault for VK_NN_vi_surface. The independent display probe checks combined graphics/present support, format, FIFO, color attachment usage, submission fence and present result. Acquisition and fence waits use five seconds each. Driver calls including device idle may still block. No graphics console competes for the window. The Vulkan and runtime tests have separate processes and share the append-only journal.

CI tests managed fixtures on Linux and the layout matcher on the host. Both NROs require hardware verification.
