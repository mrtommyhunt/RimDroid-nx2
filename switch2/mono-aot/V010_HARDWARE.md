# v0.0.10 hardware result (user-provided, complete log)
Real Switch 2, source-built modern Mono (.NET 9), not Unity Mono. The guarded token fallback resolved the original managed class, method signature and boxed Int32; actual managed invocation returned 42 and cleanup returned. No v011 hardware claims.

```text
Log: sdmc:/rimdroid-nx2-v010-00.txt
RimDroid-NX2 v0.0.10 checked managed class resolution experiment
Source-rebuilt Mono .NET 9; NOT Unity Mono.
A: attempt guarded runtime initialization once; +: exit
Full source allocator marker: 10
Runtime: 9.0.3.0 (42.42.42.42424)
SDK jitCreate: 0x0
JIT type=0 (expected staging 0)
SDK jitClose: 0x0
Dependency sdmc:/rimdroid-nx2-v010/config.ini: present
Dependency sdmc:/rimdroid-nx2-v010/Probe.dll: present
Dependency sdmc:/rimdroid-nx2-v010/lib_net9.0/System.Private.CoreLib.dll: present
Dependency sdmc:/rimdroid-nx2-v010/framework_net9.0/System.Runtime.dll: present
Dependency sdmc:/rimdroid-nx2-v010/etc/icudt77l.dat: present
Stage: dependency presence check PASS (not assembly load).
Stage: setting AOT+interpreter mode (no managed initialization).
Registering static AOT module System.Private.CoreLib.dll
Static module registration returned: System.Private.CoreLib.dll
Registering static AOT module System.Runtime.dll
Static module registration returned: System.Runtime.dll
Registering static AOT module Probe.dll
Static module registration returned: Probe.dll
Static AOT registration: PASS (not assembly load or execution).
Static-only guard armed: no dynamic executable allocation, publication or mutation allowed.
Stage: working directory set; initializing upstream runtime support.
Runtime support initialization PASS; configuring Mono loader.
Mono loader configuration returned.
Starting real mono_jit_init (AOT+interpreter).
mini_init: interpreter stub initialization
mini_init: mini_jit_init
mini_init: thread info
mini_init: arch init
mini_init: trampoline initialization
mini_init: mono_init (CoreLib/domain load)
System.Private.CoreLib
AOT module attached (not managed invocation)
mini_init: arch finish
mini_init: exception trampolines
AOT trampoline lookup:
restore_context
AOT trampoline lookup:
call_filter
AOT trampoline lookup:
throw_exception
AOT trampoline lookup:
rethrow_exception
AOT trampoline lookup:
rethrow_preserve_exception
AOT trampoline lookup:
llvm_throw_corlib_exception_trampoline
AOT trampoline lookup:
llvm_throw_corlib_exception_abs_trampoline
AOT trampoline lookup:
llvm_resume_unwind_trampoline
mini_init: GC setup
AOT trampoline lookup:
throw_corlib_exception
mini_init: register trampolines
mini_init: runtime init checked
runtime_init: GC base
runtime_init: thread init
AOT trampoline lookup:
generic_trampoline_vcall
runtime_init: diagnostics
runtime_init: GC/finalizer startup
mini_init: startup hooks
Mono initialization PASS
Runtime: 9.0.3.0 (42.42.42.42424)
Stage: opening original Probe.dll.
Probe
AOT module attached (not managed invocation)
Probe image GUID=D0513D1B-D970-432D-BF90-33E45153018E expected=d0513d1b-d970-432d-bf90-33e45153018e
Metadata rows TypeDef=2 MethodDef=1
TypeDef 0x02000001 .<Module> flags=0x0 methodList=1
TypeDef 0x02000002 RimDroidNX2.Probe flags=0x100181 methodList=1
MethodDef 0x06000001 Answer flags=0x96 RVA=0x2050
AOT name-cache lookup RimDroidNX2.Probe
AOT name-cache buckets=11 hash bucket=5 entry row=0 next=0
AOT name-cache definite miss
Checked name lookup: MonoError=0 
Checked lookup class=0x0 cache status=2
AOT cache miss without error; checked TypeDef token lookup
AOT trampoline lookup:
interp_to_native_trampoline
System.Runtime
AOT module attached (not managed invocation)
Checked token lookup: MonoError=0 
Checked class initialization: MonoError=0 
Original managed class resolution PASS
Checked MethodDef lookup: MonoError=0 
Checked method signature: MonoError=0 
Validated static Int32 Answer() token 0x06000001
Invoking managed Answer via mono_runtime_invoke
Managed Answer: PASS (42, expected 42)
GENUINE MANAGED INVOCATION PASS
Calling mono_jit_cleanup
Mono cleanup returned
Press + to exit; use a fresh homebrew process before relaunch.
Diagnostics exit requested.
```
