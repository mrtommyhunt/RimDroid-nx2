# Alpha009 GC write-barrier / region mutable-semantics audit (static)

## Scope / evidence status
- **Status:** static source audit only. No Switch 2 hardware run, no runtime repro, no proprietary game files modified.
- **Pinned baseline (VERIFIED):** `pixelomer/dotnet-runtime` commit `4a1e59e06fba330166a070eab784cc37a3232f6a` (`d939e3be...`, parent `b115efe...`, "Fix quoting in CoreCLR Horizon build helpers", 2026-09-13T23:43:31Z). Local clone inspected: `/private/var/folders/qj/6m0ffjgx2453ldctvlhncjjc0000gn/T/opencode/research/dotnet-runtime-pixelomer`.
- **Alpha008 symptom (USER-REPORTED, no artifact inspected):** passed `LoaderAllocator`, `SystemDomain`, `AppDomain`, and `JitHost` init on Switch 2; blocker reported as `BLOCKED: GC write-barrier region/mutable semantics unaudited` with backtrace resolving to `GCToEEInterface::StompWriteBarrier` -> `gc_heap::make_heap_segment` -> `initial_make_soh_regions` -> `GCHeap::Initialize`.
- **Only inspected hardware log remains Alpha007** (`/Users/tommyhunt/Downloads/rimdroid-nx2-waylith.log`, alpha007 header) which failed earlier (`HRESULT=0x8007000e` at `EE SystemDomain attach`); it is not Alpha008 evidence.

## Alpha008 backtrace-to-source map (VERIFIED)

| Frame (reported) | Pinned source | What it does |
|---|---|---|
| `GCHeap::Initialize()` | `src/coreclr/gc/gc.cpp:49366-49720` | Global GC init (`qpf`, limits, regions range/size, `gc_heap::initialize_gc(...)`), creates `GCHeap` per heap and calls `Hp->Init(i)`. |
| `GCHeap::Init(size_t hn)` / heap construction | `src/coreclr/gc/gc.cpp:49348-49363`, `15020-15066`, `15204+` | `GCHeap::Init` -> `gc_heap::make_gc_heap()` -> `init_gc_heap()`; `init_gc_heap()` performs initial region creation including `initial_make_soh_regions(__this)` (`15413-15418`, USE_REGIONS). |
| `gc_heap::initial_make_soh_regions(gc_heap*)` | `src/coreclr/gc/gc.cpp:11903-11943` | For gen2..gen0 gets initial region range, calls `make_heap_segment(...)`, calls `make_generation(...)`, records ephemeral/gen0 region. |
| `gc_heap::make_heap_segment(...)` | `src/coreclr/gc/gc.cpp:12442-12481` | `virtual_commit`s initial pages (`SEGMENT_INITIAL_COMMIT` unless large pages), computes `heap_segment_mem = new_pages + sizeof(aligned_plug_and_gap)` (regions), sets committed/reserved/used/allocated, calls `init_heap_segment(...)`. |
| `gc_heap::init_heap_segment(...)` | `src/coreclr/gc/gc.cpp:12483-12545` | Initializes segment fields; under `USE_REGIONS` sets plan gen and calls `set_region_gen_num(seg, gen_num_for_region)` (`12515`). |
| `gc_heap::set_region_gen_num(...)` | `src/coreclr/gc/gc.cpp:12196-12270` | Updates `map_region_to_generation` for region basic-region range. If gen <= `soh_gen1` and region extends outside current ephemeral bounds, takes `write_barrier_spin_lock`, computes new ephemeral low/high, calls `stomp_write_barrier_ephemeral(...)` (`12241-12243`), then publishes `ephemeral_low/high`. |
| `stomp_write_barrier_ephemeral(...)` | `src/coreclr/gc/gc.cpp:2175-2195` | Builds `WriteBarrierParameters` with `operation=WriteBarrierOp::StompEphemeral`, `is_runtime_suspended=true`, ephemeral bounds, and (under `USE_REGIONS`) region settings via `region_write_barrier_settings` (`2142-2173`); does **not** set card table/heap bounds (those are set by Initialize/Resize paths). Calls `GCToEEInterface::StompWriteBarrier(&args)`. |
| `GCToEEInterface::StompWriteBarrier(WriteBarrierParameters*)` (VM) | `src/coreclr/vm/gcenv.ee.cpp:951-1135` (`gcenv.ee.h:70` decl; `gcinterface.h:48-115` contract) | Switches on `WriteBarrierOp`. For `StompEphemeral` (runtime-suspended assert) publishes `g_ephemeral_low/high`, `g_region_to_generation_table`, `g_region_shr`, `g_region_use_bitwise_write_barrier`; on ARM64 clears bitwise flag if `!g_arm64_atomics_present` (`1085-1088`); calls `::StompWriteBarrierEphemeral(...)`. For `Initialize` publishes globals and calls resize/ephemeral stomp helpers. For `StompResize` updates card table/bounds with ordering/fence handling and may flush process write buffers / restart EE depending on actions. |

**Interpretation (HYPOTHESIS, bounded):** the reported backtrace is consistent with normal region-GC startup: initial SOH region creation makes gen0/gen1 regions and expands the ephemeral range, which triggers `StompEphemeral`. This is not by itself proof of an executable-memory write fault; it is proof only that region startup reaches the write-barrier state-publication path.

## 1) Can region GC use upstream immutable ARM64 write barriers without modifying executable memory?

### What "mutable" means in this revision (VERIFIED)
- **GC-side mutable state:** `map_region_to_generation` / `map_region_to_generation_skewed` and `ephemeral_low/high` are updated by GC (`set_region_gen_num`, `stomp_write_barrier_*`, `gc.cpp:12196-12270`, `2175-2224`).
- **VM-side mutable state:** `StompWriteBarrier` publishes globals `g_card_table`, `g_lowest/highest_address`, `g_ephemeral_low/high`, `g_region_to_generation_table`, `g_region_shr`, `g_region_use_bitwise_write_barrier` (`vm/gcenv.ee.cpp:971-1135`).
- **Executable-code mutation path exists but is gated:** `::StompWriteBarrierEphemeral/Resize` in `vm/writebarriermanager.cpp:1087-1115` only call `WriteBarrierManager` when `IsWriteBarrierCopyEnabled()`; otherwise return `SWB_PASS`. `IsWriteBarrierCopyEnabled()` defaults false (`eeconfig.cpp:115,506`, config `UNSUPPORTED_UseGCWriteBarrierCopy`). `InitThreadManager()` copies JIT patched write-barrier code into an executable buffer only when copy is enabled (`threads.cpp:1012-1155`).

### ARM64 barrier mechanism (VERIFIED)
- ARM64 has a patched write-barrier slot/table in `src/coreclr/vm/arm64/patchedcode.S`: `JIT_PatchedCodeStart/Last` (`58-67`, `180-194`), `JIT_WriteBarrier` slot (`140-143`), patchable `JIT_WriteBarrier_Table` (`150-179`), and concrete implementations including `JIT_WriteBarrier_PreGrow64/PostGrow64/SVR64/Byte_Region64/Bit_Region64` and WriteWatch variants (`360-560`).
- Region variants read `region_to_generation_table` and `region_shr` from the patch table and compare source/dest generations (`WRITE_BARRIER_REGION_CHECK_STUB`, `patchedcode.S:278-299`). Bit-region variant updates card table atomically with `stsetb` (`300-314`).
- `WriteBarrierManager` selects byte-vs-bit region barrier (`NeedDifferentWriteBarrier`, `writebarriermanager.cpp:374-458`) and, when changing barriers, copies selected implementation into the `JIT_WriteBarrier` slot via `ExecutableWriterHolder` and patches table/immediates (`ChangeWriteBarrierTo`, `268-297`, `UpdatePatchLocations/CalculatePatchLocation`).

### Feasibility answer
- **VERIFIED:** Region GC can be *logically* immutable with respect to executable barrier code in this revision when write-barrier copy/patch is not used (`StompWriteBarrier*` helpers no-op; no manager memcpy/patch). The GC still mutates data globals/table pointers/bounds.
- **VERIFIED risk:** If barrier-copy/patch mode is active (or forced on later), ARM64 region support uses runtime code copying/patching into the JIT_WriteBarrier slot (`writebarriermanager.cpp:284-297`, `threads.cpp:1012-1155`) and instruction-cache flushes. This conflicts with Horizon's strict W^X model unless the existing JIT W^X publish mechanism is used exactly as intended.
- **HYPOTHESIS:** Alpha008's "mutable semantics unaudited" gate is more likely about un-audited region-barrier mutable *state/patch contract* on Horizon (W^X + cross-core publication) than proof that `StompWriteBarrier` crashed. The code-path location is real; the failure mode is not evidenced.

## 2) Config/behavior relationships (VERIFIED)

| Item | Where | Relationship / behavior |
|---|---|---|
| `USE_REGIONS` | `src/coreclr/gc/gcpriv.h:148-170`; `src/coreclr/gc/CMakeLists.txt:112-125` | Compile-time GC mode. `gcpriv.h` defines `USE_REGIONS` for 64-bit non-standalone non-Apple non-Sun builds. CMake also builds `clrgcexp` with `-DUSE_REGIONS` and `clrgc` without it (standalone targets). Region-specific code paths (`make_heap_segment` region metadata, `set_region_gen_num` map updates, region barrier settings) are active under `USE_REGIONS`. |
| `region_to_generation_table` / `region_shr` | `src/coreclr/gc/gc.cpp:12196-12212`, `2142-2173`; `src/coreclr/gc/gcinterface.h:109-113`; `src/coreclr/vm/gcenv.ee.cpp:1080-1120`; `src/coreclr/vm/arm64/patchedcode.S:278-299` | GC maintains per-basic-region generation map and passes skewed table + shift to VM. VM publishes to globals/table used by patched ARM64 region barriers. Barrier computes `(addr >> region_shr) + region_to_generation_table` for src/dst region generations. |
| `region_use_bitwise_write_barrier` | `src/coreclr/gc/gc.cpp:2146-2172`; `src/coreclr/gc/gcinterface.h:115`; `src/coreclr/vm/gcenv.ee.cpp:1082-1125`; `src/coreclr/vm/writebarriermanager.cpp:374-458` | Selects bit-vs-byte region barrier variant. Default/REGION_BIT => true; REGION_BYTE/SERVER => false (`gc.cpp`). VM copies it but clears bitwise on ARM64 when `!g_arm64_atomics_present`. Manager chooses `WRITE_BARRIER_*_BIT_REGIONS64` vs `_BYTE_REGIONS64` based on `g_region_use_bitwise_write_barrier`. |
| `IsWriteBarrierCopyEnabled()` | `src/coreclr/vm/eeconfig.h:384-390`, `src/coreclr/vm/eeconfig.cpp:115,506`; `src/coreclr/vm/writebarriermanager.cpp:1087-1137`; `src/coreclr/vm/threads.cpp:1012-1155` | Config gate (`UNSUPPORTED_UseGCWriteBarrierCopy`, default false). Controls whether runtime copies write-barrier code into a separate executable buffer and whether Stomp* manager updates run. It does **not** create the region map; it only gates copy/patch behavior. |

## 3) Supported non-region GC build config in this revision (VERIFIED + recommendation)

- **VERIFIED available build targets:** `src/coreclr/gc/CMakeLists.txt` builds `clrgcexp` (standalone+regions, ARM64/AMD64) with `-DUSE_REGIONS` and also builds `clrgc` (standalone+segments) without `USE_REGIONS` (`112-125` comments and defs).
- **VERIFIED config surface:** standalone GC selection exists (`GCConfig::GetGCName/GCPath`, `gcconfig.h:141-142`), and sample/standalone loading paths exist in source.
- **HYPOTHESIS (operational):** for Horizon bring-up risk reduction, preferring the non-region `clrgc`/segments build is likely safer than region GC because it removes `map_region_to_generation`/ephemeral-stomp-on-region-creation complexity and the region-barrier selection path. It does **not** remove all write barriers.
- **Recommendation:** treat non-region GC as the preferred *diagnostic/bring-up* A/B configuration if the pinned Horizon build scripts can load `clrgc` cleanly; keep region GC as the target only after barrier/state publication is audited on Switch 2.

## 4) ARM64 barrier / card-table / atomics / ordering audit (static)

- **Barrier kind:** ARM64 region barriers are table-driven (patchable literals) and generation-map-driven (`patchedcode.S:150-179`, `278-299`). Byte/bit region variants check ephemeral bounds, then region generations, then card table/card bundle (`360-560`).
- **Card table update:** non-bit region uses byte store (`0xFF`); bit-region uses atomic `stsetb` for card-byte bit (`patchedcode.S:300-327`). Card bundle update is plain byte store behind feature macro.
- **Atomics:** ARM64 bitwise region barrier depends on ARMv8.1 LSE atomic (`stsetb` comment, `patchedcode.S:311-314`). VM disables bitwise selection when `!g_arm64_atomics_present` (`gcenv.ee.cpp:1085-1125`). `g_arm64_atomics_present` is set in VM code (`vm/codeman.cpp:1654`, declared `util.hpp`).
- **Cross-core ordering/publication:**
  - `StompResize` has explicit ordering/fence handling and process write-buffer flushes on weak-order archs and special restart/suspend handling (`gcenv.ee.cpp:966-1071`).
  - `StompEphemeral` publishes globals then calls `StompWriteBarrierEphemeral`; no explicit process fence in this function, but it asserts runtime suspended and GC passes `is_runtime_suspended=true` (`gc.cpp:2188`, `gcenv.ee.cpp:1073-1091`). This is safe only if suspension/publish invariants hold on Horizon.
  - `set_region_gen_num` uses `write_barrier_spin_lock` and publishes `ephemeral_low/high` after `stomp_write_barrier_ephemeral` (`gc.cpp:12196-1265`).
- **Executable-memory mutation risk:** `ChangeWriteBarrierTo` memcpy's barrier code into executable slot (`writebarriermanager.cpp:284-296`); `FlushWriteBarrierInstructionCache` flushes when copy enabled (`1110-1114`). `ExecutableWriterHolder` uses PAL_JitWriteProtect on Apple ARM64/non-DACCESS (`inc/executableallocator.h:300-360`) and RW mapping otherwise. Horizon must satisfy the same W^X invariant as JIT patching; this is an audit hotspot.

## 5) Pinned Horizon port and public Switch 2 references (licensed/public evidence only)

- **Pinned Horizon/libnx GC OS layer (VERIFIED):** `src/coreclr/gc/libnx/gcenv.libnx.cpp` provides GC reserve/commit/decommit/reset/release over `nxvm_*`; logs `GCReserve` before reserve and commit failures; no write-barrier stomp/patch code (`1-120+`). This is memory provisioning, not barrier semantics.
- **Pinned Horizon profile constraints (VERIFIED):** `docs/workflow/libnx-supported-profile.md` states executable mappings use owned backing and separate writable/executable views with cache publication through Horizon APIs; ordinary heap pages cannot be arbitrarily executable; external native module loading unsupported.
- **Public STS2/OunceDew reference (VERIFIED, compatibility evidence only):** `OunceDew-Valley/runtime/switch2/coreclr_mmap.inc` and identical `ounce-the-spire-2/.../coreclr_mmap.inc` zero newly mapped/reused memory to avoid stale references (`~50-60`). No public write-barrier/region-GC stomp adaptation found in searched switch2 runtime files. Not WaylithCLR source; not a GC barrier fix proof.
- **WaylithCLR source (UNVERIFIED):** no public source/patch queue/license evidence for `10.0.15-waylithclr.dev` in this audit.

## 6) Smallest safe source-level change candidates (no implementation applied)

1. **Diagnostic-only (safest first):** add targeted Horizon-only tracing around `set_region_gen_num` / `stomp_write_barrier_ephemeral` / `GCToEEInterface::StompWriteBarrier` (op, ephemeral bounds, region_shr, bitwise flag, atomics-present, runtime-suspended, thread). No behavior change. Guard under existing diagnostic switch.
2. **Force byte-region barrier on Horizon ARM64 (if LSE/atomic publication uncertain):** when `TARGET_HORIZON`/libnx ARM64, clear `region_use_bitwise_write_barrier` regardless of `g_arm64_atomics_present` or force `GCConfig::WRITE_BARRIER_REGION_BYTE` selection. This keeps region GC but avoids `stsetb` bitwise card update path (`gc.cpp:2142-2173`, `vm/gcenv.ee.cpp:1082-1125`). Risk: perf/behavioral delta; still uses region map.
3. **A/B bring-up mode: prefer non-region standalone GC (`clrgc`) on Horizon:** build/package/select `clrgc` (segments) instead of `clrgcexp` (regions) for Switch 2 bring-up. This avoids region map/stomp-on-region-creation path entirely. Risk: different GC behavior/perf; must confirm loader selects expected GC.
4. **Do NOT do:** disable write barriers, disable card marking, make executable memory RWX, or fake init success.

## 7) Regression tests for genuine CoreCLR startup (proposed, not run)

- **Build/config checks (static/CI):** assert Horizon package selects intended GC binary (`clrgc` vs `clrgcexp`) and record `USE_REGIONS`/write-barrier config in startup diagnostics.
- **Runtime startup trace (on-device):** confirm sequence reaches past `GCHeap::Initialize()` to next milestone (e.g., next EE init stage) with no barrier stomp fault; capture whether `StompWriteBarrier` op=Initialize/Ephemeral occurred and selected barrier type.
- **Write-barrier correctness smoke (managed, post-startup):** allocate cross-generational references in a tight loop (young->old and old->young patterns), force gen0/gen1 collections, verify survivor/object graph integrity; run with conservative verification flags where available (`HeapVerify`/stress modes) on desktop first.
- **Horizon W^X audit test:** instrument/verify no executable memcpy/patch path is taken when copy disabled; if copy enabled, ensure only JIT write-protect path is used and instruction cache flush is valid.
- **A/B:** same startup with `clrgc` (segments) and `clrgcexp` (regions, byte barrier forced) to isolate region-map/barrier-selection issues.

## 8) Likely next init blockers after `GCHeap::Initialize` (HYPOTHESIS, ranked)

1. **GC/VM post-init contract mismatch on Horizon (medium):** after `GCHeap::Initialize()` returns, EE continues with handle table/finalizer/thread/assembly loading setup; any Horizon-specific assumption in GCToOSInterface (suspend/resume, write-watch disabled, memory limits) could surface next.
2. **Executable-code publication / W^X interactions (medium):** if any later path enables barrier copy or JIT patching, Horizon W^X/publication rules may fault (profile requires separate writable/executable views and explicit publication).
3. **Thread suspension / FlushProcessWriteBuffers semantics on Horizon (medium):** region GC relies on runtime suspension and process write-buffer flushes (`gcenv.ee.cpp` resize path; libnx flush implementation). Mismatch could cause stale barrier state on other cores.
4. **Native P/Invoke/module loading (known, high for RimWorld):** pinned Horizon profile states external native module loading unsupported; RimWorld requires many native deps. This is unrelated to the GC barrier but likely blocks actual game startup after runtime init.
5. **No R2R / IL-only + framework compatibility (known):** profile requires IL deployment and version-matched CoreLib/framework; mismatches can fail after GC/init.

## Bottom line
- **VERIFIED:** The Alpha008-reported backtrace maps cleanly to region-GC initial SOH region creation -> region-gen map update -> ephemeral write-barrier stomp path in this pinned revision.
- **VERIFIED:** In default config, write-barrier copy/patch is disabled (`IsWriteBarrierCopyEnabled` false), so `StompWriteBarrierEphemeral/Resize` manager calls are no-ops; the path still mutates barrier globals/state.
- **VERIFIED:** A non-region standalone GC target (`clrgc`) exists alongside region `clrgcexp` in this revision.
- **HYPOTHESIS:** The real Switch 2 risk is un-audited region-barrier mutable-state/publication (or accidental copy-patch path) under Horizon W^X/threading, not necessarily an inherent need to patch barrier code bytes.
