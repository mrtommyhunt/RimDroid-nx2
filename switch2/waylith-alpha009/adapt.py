#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Alpha009: upstream classic-barrier experiment, with inherited fail-closed guards."""
from pathlib import Path
import sys, subprocess
r=Path(sys.argv[1]); here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-alpha008/adapt.py"),str(r)])
def once(s,a,b):
    assert s.count(a)==1, (a,s.count(a))
    return s.replace(a,b)
def edit(path,fn):
    p=r/path; p.write_text(fn(p.read_text()))
def gc(s):
    s=once(s,'#include "gcenv.h"','#include "gcenv.h"\n#if defined(TARGET_LIBNX) && defined(HOST_ARM64) && !defined(BUILD_AS_STANDALONE)\nextern "C" void WaylithStartupTrace(const char*) __attribute__((weak));\nextern "C" void WaylithGCConfigTrace(long long, size_t) __attribute__((weak));\n#endif')
    a='    switch (GCConfig::GetGCWriteBarrier())'
    s=once(s,a,'''#if defined(TARGET_LIBNX) && defined(HOST_ARM64) && !defined(BUILD_AS_STANDALONE)
    // RhpAssignRefArm64 uses a byte covering 8 GC cards (address >> 11).
    static_assert(card_size * 8 == 2048, "classic barrier card layout mismatch");
    static_assert(GCConfig::WRITE_BARRIER_SERVER == 3, "GC flavor changed");
    if (WaylithGCConfigTrace) WaylithGCConfigTrace(
        static_cast<long long>(GCConfig::GetGCWriteBarrier()), card_size);
#endif
'''+a)
    a='                stomp_write_barrier_ephemeral (new_ephemeral_low, new_ephemeral_high,\n                                               map_region_to_generation_skewed, (uint8_t)min_segment_size_shr);'
    s=once(s,a,'''#if defined(TARGET_LIBNX) && defined(HOST_ARM64) && !defined(BUILD_AS_STANDALONE)
                if (WaylithStartupTrace) WaylithStartupTrace("GC set_region_gen_num: before ephemeral stomp");
#endif
'''+a+'''
#if defined(TARGET_LIBNX) && defined(HOST_ARM64) && !defined(BUILD_AS_STANDALONE)
                if (WaylithStartupTrace) WaylithStartupTrace("GC set_region_gen_num: ephemeral stomp returned");
#endif''')
    return s
edit('src/coreclr/gc/gc.cpp',gc)
def vm(s):
    a='void GCToEEInterface::StompWriteBarrier(WriteBarrierParameters* args)\n{'
    s=once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
extern "C" void WaylithGCBarrierTrace(int, int, int, int, const void*, const void*, const void*, const void*, const void*, unsigned, int) __attribute__((weak));
#endif
'''+a+'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
    if (args && WaylithGCBarrierTrace)
        WaylithGCBarrierTrace(static_cast<int>(args->operation), args->is_runtime_suspended,
            IsWriteBarrierCopyEnabled(), g_arm64_atomics_present,
            args->ephemeral_low, args->ephemeral_high, args->card_table,
            args->lowest_address, args->region_to_generation_table,
            args->region_shr, args->region_use_bitwise_write_barrier);
#endif''')
    # Preserve the complete inherited fail-closed predicate; do NOT loosen it.
    a='    if (!args || IsWriteBarrierCopyEnabled() || args->region_to_generation_table != nullptr ||\n        args->region_use_bitwise_write_barrier || args->region_shr != 0)'
    assert s.count(a)==1
    return s
edit('src/coreclr/vm/gcenv.ee.cpp',vm)
def host(s):
    s=s.replace('Alpha008','Alpha009').replace('alpha008','alpha009')
    a='               setenv("DOTNET_gcServer","0",1))'
    s=once(s,a,'''               setenv("DOTNET_gcServer","0",1) ||
               setenv("DOTNET_GCWriteBarrier","3",1))''')
    a='            coreclr_set_error_writer(error_writer);'
    s=once(s,a,'''            if(!alphaStage(waylith,"GCWriteBarrier=3 requested; workstation GC, no barrier copy, guard retained"))svcExitProcess();
'''+a)
    a='''extern "C" void WaylithStartupTrace(const char* stage){
    if(output && !alphaStage(output,stage)) svcExitProcess();
}'''
    s=once(s,a,a+'''
extern "C" void WaylithGCConfigTrace(long long flavor,size_t card){
    if(!output)return;
    fprintf(output,"GC effective write-barrier flavor=%lld card bytes=%zu (classic expects 3 / 256)\\n",flavor,card);
    if(!alphaSync(output))svcExitProcess();
}
extern "C" void WaylithGCBarrierTrace(int op,int suspended,int copy,int atomics,
    const void* low,const void* high,const void* card,const void* heapLow,const void* region,
    unsigned shift,int bitwise){
    if(!output)return;
    fprintf(output,"GC StompWriteBarrier op=%d suspended=%d copy=%d atomics=%d ephemeral=[%p,%p) card=%p heapLow=%p regions=%p shift=%u bitwise=%d\\n",
        op,suspended,copy,atomics,low,high,card,heapLow,region,shift,bitwise);
    if(!alphaSync(output))svcExitProcess();
}''')
    assert 'CoreCLR initialized; managed invocation blocked by static code guard' in s
    return s
edit('src/coreclr/pal/tests/libnx/host/main.cpp',host)
edit('src/coreclr/pal/tests/libnx/host/alpha_journal.h',lambda s:once(s,'Boot: Waylith alpha008 timestamp=','Boot: Waylith alpha009 timestamp='))
def mapping(s):
    assert s.count('waylith-alpha008-fixtures/')==2
    return s.replace('waylith-alpha008-fixtures/','waylith-alpha009-fixtures/')
edit('src/coreclr/pal/src/map/libnx/mapping.cpp',mapping)
def startup(s):
    a='        IfFailGo(hr);\n\n        if (WaylithStartupTrace) WaylithStartupTrace("EE exception handling");'
    return once(s,a,'        IfFailGo(hr);\n        if (WaylithStartupTrace) WaylithStartupTrace("EE GC heap Initialize returned PASS (not managed execution)");\n\n        if (WaylithStartupTrace) WaylithStartupTrace("EE exception handling");')
edit('src/coreclr/vm/ceemain.cpp',startup)
s=(r/'src/coreclr/utilcode/executableallocator.cpp').read_text()
for name in ('Commit executable','MapRW','AllocateThunksFromTemplate'):
    assert s.count('WaylithStopExecutable("BLOCKED: ExecutableAllocator::'+name+'");')==1
assert 'Waylith: unowned protection change blocked' in (r/'src/coreclr/pal/src/map/libnx/virtual.cpp').read_text()
subprocess.check_call(["git","-C",str(r),"diff","--check"])
