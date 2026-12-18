#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Use pinned CoreCLR's immutable write-barrier option, not an executable copy."""
from pathlib import Path
import sys,subprocess
r=Path(sys.argv[1]); here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-alpha005/adapt.py"),str(r)])
def once(s,old,new):
    assert s.count(old)==1,old
    return s.replace(old,new)
def edit(path,fn):
    p=r/path; p.write_text(fn(p.read_text()))
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)'
trace='extern "C" void WaylithStartupTrace(const char*) __attribute__((weak));'
# Upstream has an explicit non-copying mode. Lock it for this diagnostic,
# regardless of user environment, rather than allow executable mutation.
edit("src/coreclr/vm/eeconfig.cpp",lambda s:once(s,
    "    fIsWriteBarrierCopyEnabled = CLRConfig::GetConfigValue(CLRConfig::UNSUPPORTED_UseGCWriteBarrierCopy) != 0;",
    """#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
    fIsWriteBarrierCopyEnabled = false;
#else
    fIsWriteBarrierCopyEnabled = CLRConfig::GetConfigValue(CLRConfig::UNSUPPORTED_UseGCWriteBarrierCopy) != 0;
#endif"""))
def threads(s):
    s=once(s,'#include "common.h"','#include "common.h"\n'+guard+'\n'+trace+'\nextern "C" int WaylithVerifyStaticBarrier(const void*) __attribute__((weak));\n#endif\n')
    # Insert immediately before the copy branch in InitThreadManager (not other callers).
    anchor='    if (IsWriteBarrierCopyEnabled())\n    {\n        s_barrierCopy = ExecutableAllocator::Instance()->Reserve(g_SystemInfo.dwAllocationGranularity);'
    s=once(s,anchor,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
    if (IsWriteBarrierCopyEnabled() || s_barrierCopy != nullptr)
    {
        if (WaylithStartupTrace) WaylithStartupTrace("BLOCKED: mutable write-barrier copy selected");
        abort();
    }
    if (WaylithStartupTrace) WaylithStartupTrace("EE thread manager: immutable upstream write-barrier mode");
#endif
'''+anchor)
    anchor='    IfFailThrow(Thread::CLRSetThreadStackGuarantee(Thread::STSGuarantee_Force));\n\n    ThreadStore::InitThreadStore();'
    s=once(s,anchor,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
    // The original no-copy branch must have selected the prelinked helper.
    // Check the pointer and permissions without executing any GC helper.
    if (s_barrierCopy != nullptr || JIT_WriteBarrier_Table_Loc != nullptr ||
        JIT_WriteBarrier_Loc != (void*)RhpAssignRef ||
        !WaylithVerifyStaticBarrier || WaylithVerifyStaticBarrier(JIT_WriteBarrier_Loc) != 0)
    {
        if (WaylithStartupTrace) WaylithStartupTrace("BLOCKED: static write-barrier pointer or mapping invalid");
        abort();
    }
    if (WaylithStartupTrace) WaylithStartupTrace("EE static barrier selection PASS (RX only; not GC semantics)");
#endif
    if (WaylithStartupTrace) WaylithStartupTrace("EE thread manager: stack guarantee / thread store");
'''.replace('    if (WaylithStartupTrace) WaylithStartupTrace("EE thread manager: stack guarantee / thread store");\n',guard+'\n    if (WaylithStartupTrace) WaylithStartupTrace("EE thread manager: stack guarantee / thread store");\n#endif\n')+anchor)
    return s
edit("src/coreclr/vm/threads.cpp",threads)
# Region barriers use different generation-map semantics. Do not allow the
# immutable classic barrier to be selected for an unverified region mode.
def gc(s):
    s=once(s,'#include "common.h"','#include "common.h"\n'+guard+'\n'+trace+'\n#endif\n')
    old='void GCToEEInterface::StompWriteBarrier(WriteBarrierParameters* args)\n{\n    assert(args != nullptr);'
    return once(s,old,'''void GCToEEInterface::StompWriteBarrier(WriteBarrierParameters* args)
{
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
    if (!args || IsWriteBarrierCopyEnabled() || args->region_to_generation_table != nullptr ||
        args->region_use_bitwise_write_barrier || args->region_shr != 0)
    {
        if (WaylithStartupTrace) WaylithStartupTrace("BLOCKED: GC write-barrier region/mutable semantics unaudited");
        abort();
    }
    if (args->operation == WriteBarrierOp::Initialize && WaylithStartupTrace)
        WaylithStartupTrace("EE GC classic write-barrier initialization; no code patch");
#endif
    assert(args != nullptr);''')
edit("src/coreclr/vm/gcenv.ee.cpp",gc)
def mapper(s):
    assert 'waylith-alpha005-fixtures/' in s
    return s.replace('waylith-alpha005-fixtures/','waylith-alpha006-fixtures/')+'''
// Check the actual linked text mapping, with no executable allocation or call.
extern "C" int WaylithVerifyStaticBarrier(const void* code) {
    if (!code || (reinterpret_cast<uintptr_t>(code)&3) || !query(code,4,Perm_Rx)) return 1;
    return 0;
}
'''
edit("src/coreclr/pal/src/map/libnx/mapping.cpp",mapper)
edit("src/coreclr/vm/ceemain.cpp",lambda s:once(s,'        InitThreadManager();','        InitThreadManager();\n        if (WaylithStartupTrace) WaylithStartupTrace("EE thread manager returned PASS");'))
edit("src/coreclr/pal/tests/libnx/host/main.cpp",lambda s:s.replace("Alpha005","Alpha006").replace("alpha005","alpha006"))
edit("src/coreclr/pal/tests/libnx/host/alpha_journal.h",lambda s:once(s,"Boot: Waylith alpha005 timestamp=","Boot: Waylith alpha006 timestamp="))
s=(r/"src/coreclr/utilcode/executableallocator.cpp").read_text()
for name in ("Commit executable","MapRW","AllocateThunksFromTemplate"):
    assert s.count('WaylithStopExecutable("BLOCKED: ExecutableAllocator::'+name+'");')==1
subprocess.check_call(["git","-C",str(r),"diff","--check"])
