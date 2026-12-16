# v0.0.3 hardware evidence

Tester-supplied logs, Switch 2/kaiHEN. Built commit 0d17a6496eb5e73345bdcf66a59db17b0b13acb1,
[CI run 49928458024](https://github.com/mrtommyhunt/RimDroid-nx2/actions/runs/49928458024),
[artifact 17059587707](https://github.com/mrtommyhunt/RimDroid-nx2/actions/runs/49928458024/artifacts/17059587707).
Prior branches/builds unchanged. Test 01 missing fixture (errno 2) did not exercise loader;
test 02 passed ELF validation, symbol resolution, load/call/close. Both passed all bounded
heap and JIT probes. Kernel charged stayed constant; heap reservation was 9463959552 bytes
(8.81 GiB); uncharged bytes are not malloc headroom. No maximum allocatable heap established.
Both logs record exit requested, not independently confirmed return.

## Session 01

```text
RimDroid-NX2 v0.0.3 runtime diagnostics
Kernel total: 9563013120 B (rc 0x0)
Kernel charged: 9558994944 B (rc 0x0)
Uncharged: 4018176 B (NOT malloc headroom)
Loader heap reservation: 9463959552 B
SD capacity: 241659 MiB
SD free:     49019 MiB
Save SD log before running optional probes.
Press A to create the SD log first.
Press A to create the SD log first.
SD log write/readback: PASS
Log: sdmc:/rimdroid-nx2-v003-01.txt
Kernel total: 9563013120 B (rc 0x0)
Kernel charged: 9558994944 B (rc 0x0)
Uncharged: 4018176 B (NOT malloc headroom)
Loader heap reservation: 9463959552 B
Heap 64 KiB page touch/readback/free: PASS
Heap 1024 KiB page touch/readback/free: PASS
Heap 4096 KiB page touch/readback/free: PASS
Heap 16384 KiB page touch/readback/free: PASS
Heap 65536 KiB page touch/readback/free: PASS
Kernel total: 9563013120 B (rc 0x0)
Kernel charged: 9558994944 B (rc 0x0)
Uncharged: 4018176 B (NOT malloc headroom)
Loader heap reservation: 9463959552 B
Only tested sizes; no maximum heap estimate.
Reading fixed fixture: sdmc:/rimdroid-nx2-v003-probe.so
Fixture open: FAIL (errno 2)
JIT probe starting.
jitCreate(4096): 0x0
Writable transition: 0x0
Publish RX: 0x0
About to call known synthetic ARM64 RX code.
RX returned 42 (expected 42)
Republish writable: 0x0
Republish RX: 0x0
About to call republished RX.
Republished RX returned 43 (expected 43)
jitClose: 0x0
Synthetic executable memory: PASS
Diagnostics exit requested.
```

## Session 02

```text
RimDroid-NX2 v0.0.3 runtime diagnostics
Kernel total: 9563013120 B (rc 0x0)
Kernel charged: 9558994944 B (rc 0x0)
Uncharged: 4018176 B (NOT malloc headroom)
Loader heap reservation: 9463959552 B
SD capacity: 241659 MiB
SD free:     49019 MiB
Save SD log before running optional probes.
SD log write/readback: PASS
Log: sdmc:/rimdroid-nx2-v003-02.txt
Reading fixed fixture: sdmc:/rimdroid-nx2-v003-probe.so
ELF64 AArch64 ET_DYN RX segment + probe_add: PASS
jitCreate(4096): 0x0
Writable transition: 0x0
Publish RX: 0x0
About to call known synthetic ARM64 RX code.
RX returned 42 (expected 42)
jitClose: 0x0
Synthetic library load/call/close: PASS
Kernel total: 9563013120 B (rc 0x0)
Kernel charged: 9558994944 B (rc 0x0)
Uncharged: 4018176 B (NOT malloc headroom)
Loader heap reservation: 9463959552 B
Heap 64 KiB page touch/readback/free: PASS
Heap 1024 KiB page touch/readback/free: PASS
Heap 4096 KiB page touch/readback/free: PASS
Heap 16384 KiB page touch/readback/free: PASS
Heap 65536 KiB page touch/readback/free: PASS
Kernel total: 9563013120 B (rc 0x0)
Kernel charged: 9558994944 B (rc 0x0)
Uncharged: 4018176 B (NOT malloc headroom)
Loader heap reservation: 9463959552 B
Only tested sizes; no maximum heap estimate.
JIT probe starting.
jitCreate(4096): 0x0
Writable transition: 0x0
Publish RX: 0x0
About to call known synthetic ARM64 RX code.
RX returned 42 (expected 42)
Republish writable: 0x0
Republish RX: 0x0
About to call republished RX.
Republished RX returned 43 (expected 43)
jitClose: 0x0
Synthetic executable memory: PASS
Diagnostics exit requested.
```
