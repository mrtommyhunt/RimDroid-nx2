# v0.0.5 hardware evidence (user supplied)
Tested partial source allocator NRO: run 49932981839, artifact 17060894726, commit 30c09ba7c34c0a4adc84326b6ddbd87a0e263834.

```text
RimDroid-NX2 v0.0.5 Mono staging experiment
Log: sdmc:/rimdroid-nx2-v005-00.txt
Source-built allocator marker: 5
Linked Mono runtime: 9.0.3.0 (42.42.42.42424)
A: run bounded actual allocator probe; +: exit
Actual Mono allocator create: PASS, backend=0
Exact range #1 publish: 0
Unpublished neighbour stays zero: PASS
Calling published function #1
Published function #1: 42 (expected 42)
Exact range #2 publish: 0
Calling published function #2
Published function #2: 43 (expected 43)
Live-code overwrite rejected: PASS (-3)
Existing RX unchanged: 42 (expected 42)
Out-of-bounds rejected: PASS (-2)
Closing actual Mono allocator mapping
Allocator close returned
Mono allocator diagnostic: PASS
MANAGED BLOCKED: live patch and cross-thread entry not audited.
No managed code executed.
Press + to exit.
Diagnostics exit requested.
```
Full native source build: run 49933339872, source-rebuild job 153902354087 SUCCESS; native archive artifact 17059969134, log 17060168608. Commit 5e125720b282773a1bf629c02d3b0c2b46e38eb1. Build log: 0 warnings, 0 errors; verifies rd_nx_staging_abi and mono_codeman_disable_write_range_ex. The separate allocator repeat failed SDK setup HTTP403; the earlier hardware artifact was successful. The full archive had not been linked into a hardware-tested NRO then.
