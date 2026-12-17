# v0.0.9 hardware log — supplied by user
Successful real Mono initialization and Probe.dll AOT attachment, class lookup fails, clean runtime cleanup and diagnostics exit. No managed invocation reached.
```text
Log: sdmc:/rimdroid-nx2-v009-00.txt
RimDroid-NX2 v0.0.9 static AOT interpreter initialization experiment
Source-rebuilt Mono .NET 9; NOT Unity Mono.
A: attempt guarded runtime initialization once; +: exit
Full source allocator marker: 9
Runtime: 9.0.3.0 (42.42.42.42424)
SDK jitCreate: 0x0
JIT type=0 (expected staging 0)
SDK jitClose: 0x0
Dependency sdmc:/rimdroid-nx2-v009/config.ini: present
Dependency sdmc:/rimdroid-nx2-v009/Probe.dll: present
Dependency sdmc:/rimdroid-nx2-v009/lib_net9.0/System.Private.CoreLib.dll: present
Dependency sdmc:/rimdroid-nx2-v009/framework_net9.0/System.Runtime.dll: present
Dependency sdmc:/rimdroid-nx2-v009/etc/icudt77l.dat: present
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
Class resolution FAIL
Calling mono_jit_cleanup
Mono cleanup returned
Press + to exit; use a fresh homebrew process before relaunch.
Diagnostics exit requested.
```
