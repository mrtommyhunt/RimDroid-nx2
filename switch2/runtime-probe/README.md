# v0.0.3 runtime milestone

## Hardware baseline (tester report, not a new CI run)

v0.0.1: bootstrap launched; A and B input detected; + returned cleanly.
Original branch switch2/bootstrap-native-nro, commit 2ac6bc54e1049768b0926c1875efe5ce4dd6329f,
[CI](https://github.com/mrtommyhunt/RimDroid-nx2/actions/runs/49907397551).

v0.0.2: branch switch2/diagnostics-v0.0.2, commit 472bcb2dd27f9d46332a3195ef70a43572affdee,
[CI](https://github.com/mrtommyhunt/RimDroid-nx2/actions/runs/49918931304).
Observed hardware log:

```text
RimDroid-NX2 v0.0.2 diagnostics
Process memory limit: 9120 MiB
Process memory used:  9116 MiB
Process headroom:     3 MiB (estimate)
64 KiB allocation/readback: PASS
SD capacity: 241659 MiB
SD free:     49020 MiB
GPU test is optional; not yet run.
SD log write/readback: PASS
Log: sdmc:/rimdroid-nx2-v002-00.txt
Starting GPU test. A toggles green/blue, B or + exits GPU.
GL vendor: Mesa
GL renderer: zink Vulkan 1.4(Switch 2 GPU (NVK model 0x808) (MESA_NVK))
GL version: OpenGL ES 3.2 Mesa 26.2.2 (git-97d70925dc)
EGL surface: 1280x720
GPU green pixel readback: PASS (0,255,0; GL 0x0)
GPU first frame presented: PASS
GPU test result: PASS
Diagnostics exit requested.
```

The log does not independently confirm color toggling or return to loader;
those are not recorded as passes. v0.0.1 and v0.0.2 branches and original artifacts
are unchanged. New branch also rebuilds both previous applications.

## Fixed target

User-owned vanilla Linux Steam RimWorld **1.6.4633 rev1270**, Unity **2022.3.35f1**,
Mono backend. User's local read-only analysis found x86-64 Linux native binaries,
102 managed DLLs, and ARM64 Android Unity player reference in RimDroid's
user-supplied Unity Android Support workflow (il2mono). These are reported observations,
not re-inspected by this repo. No game, Unity, Steam, Burst or other proprietary
binaries are included. No claims of a working game port or general loader.
This milestone tests ARM64 runtime primitives before considering Mono or Unity.

## API and reference review

- [abreloaded_nx2 so_util.c](https://github.com/githubuser77777/abreloaded_nx2/blob/main/source/so_util.c):
  ELF load mapping, separate code/data handling, RO-assisted mapping and cache
  coherency; uses private weak code-map hooks, which this project deliberately avoids.
  Repository MIT license reviewed; no source copied.
- [OunceDew-Valley](https://github.com/DylanStrine/OunceDew-Valley):
  MIT repository license reviewed. Its [staging patch](https://github.com/DylanStrine/OunceDew-Valley/blob/main/patches/coreclr-hostcodeheap-kaihen-staging.patch)
  demonstrates why a writable staging address is not necessarily a physical alias
  of RX; publish before reading/executing RX. No patches or third-party runtime code copied.
- [kaiHEN public JIT guide](https://github.com/ouncebrew/kaihen/blob/main/libkaihen/JIT.md)
  and [libounce JIT header](https://github.com/ouncebrew/libounce/blob/main/nx/include/switch/kernel/jit.h)
  document Jit, jitCreate, jitGetRwAddr, jitGetRxAddr, jitTransitionToWritable,
  jitTransitionToExecutable, jitClose, and linkage -lkaihen. kaiHEN provider
  libkaihen/LICENSE is ISC. SDK toolchain setup is MIT, linked SDK libraries have
  their own licenses. No copied reference source. Docker recipe pinned to
  ounce-devkit 707bcc9f2ce4042bd34eff03b6d3f7eb2670aa2b; installed package versions
  are rolling and printed in CI. API sources inspected on main, not a guarantee
  that an older installed loader supports the same service commands.
- [libounce heap startup](https://github.com/ouncebrew/libounce/blob/main/nx/source/runtime/init.c)
  uses loader heap override when present, otherwise can reserve most remaining
  process memory. Thus kernel charged memory is not malloc consumption.
  v0.0.3 prints raw kernel bytes and reported loader reservation, then tests
  a maximum of 64 MiB in one allocation at a time, touches every 4 KiB and frees.
  The 3 MiB reading is a kernel uncharged estimate, not allocatable heap.
  This explanation is supported by source but needs hardware confirmation.

## Scope and hardware checklist

Install the two generated files: place rimdroid-nx2-runtime-v003.nro in
sd:/switch/ and rimdroid-nx2-v003-probe.so at SD root. Use the same verified
homebrew environment as v0.0.2; do not change system firmware or configurations.
The JIT provider may require a compatible kaiHEN/hbloader. No game files needed.

1. Launch NRO. Confirm v0.0.3 and kernel/loader/SD output.
2. A: save a NEW exclusive log, expect SD log write/readback PASS.
3. X: heap probes 64 KiB, 1, 4, 16, 64 MiB; record each, raw counters before
   and after. Stops on first failed allocation/readback.
4. Y: one 4 KiB JIT buffer; expected 42, then republish and expected 43;
   expect successful close. No concurrent threads or direct private syscalls.
5. B: reads at most 641 bytes of the exact original fixture; checks ELF64
   AArch64 ET_DYN, single RX PT_LOAD, symbol probe_add, exact byte allowlist;
   maps only its eight known code bytes via Jit (not dlopen), calls with 35
   expecting 42, and closes. No imports, relocations, constructors or TLS.
   It is deliberately a restricted synthetic ELF code-segment loader, not
   a general dynamic linker. Host test rejects truncation and every one-byte
   mutation. SDK errors block subsequent runtime execution for this session.
6. +: exit. Verify actual return to loader and send sdmc:/rimdroid-nx2-v003-XX.txt.
   If any error or freeze, stop and retain the log; no repeated stress attempts.

The log is checkpointed before executable calls but power loss may still lose
data. Tests are opt-in, once each per launch, and a runtime crash remains possible.
CI compilation/host fixture validation do not prove hardware execution.
