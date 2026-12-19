#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess, sys
here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha015/adapt.py'),str(r)])
root=r/'src/coreclr'
def once(s,a,b):
    if s.count(a)!=1:
        raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def patch(name,fn):
    path=root/name
    path.write_text(fn(path.read_text()))

# Keep both paths compiled as in upstream checked ARM64 builds. Change only
# the pinned Horizon native target. Never fall back to an executable writer.
def features(s):
    a='    set(FEATURE_CORECLR_CACHED_INTERFACE_DISPATCH $<IF:$<CONFIG:Debug,Checked>,1,0>)'
    return once(s,a,'''    if(CLR_CMAKE_TARGET_LIBNX AND CLR_CMAKE_TARGET_ARCH_ARM64)
      set(FEATURE_CORECLR_CACHED_INTERFACE_DISPATCH 1)
    else()
  '''+a+'''
    endif()''')
def config(s):
    a='    fUseCachedInterfaceDispatch = CLRConfig::GetConfigValue(CLRConfig::INTERNAL_UseCachedInterfaceDispatch) != 0;'
    return once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
    fUseCachedInterfaceDispatch = true;
#else
'''+a+'\n#endif')
def atomic(s):
    a='static void * UpdatePointerPairAtomically('
    s=once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
extern "C" void Rd16Pair(const void*);
extern "C" bool Rd16AtomicProbe()
{
    alignas(16) int64_t pair[2]={11,22};
    int64_t expected[2]={11,22};
    if (PalInterlockedCompareExchange128(pair,44,33,expected)!=1 ||
        pair[0]!=33 || pair[1]!=44 || expected[0]!=11 || expected[1]!=22)
        return false;
    if (PalInterlockedCompareExchange128(pair,66,55,expected)!=0 ||
        pair[0]!=33 || pair[1]!=44 || expected[0]!=33 || expected[1]!=44)
        return false;
    return true;
}
#endif
'''+a)
    a='    int64_t rgComparand[2] = { 0 , 0 };'
    return once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
    Rd16Pair(pPairLocation);
#endif
'''+a)
def dispatch(s):
    a='BYTE* GenerateDispatchStubCellEntrySlot(LoaderAllocator *pLoaderAllocator, TypeHandle ownerType, int methodSlot, LCGMethodResolver *pResolver)'
    s=once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
#ifndef FEATURE_CACHED_INTERFACE_DISPATCH
#error Alpha016 requires cached interface dispatch
#endif
extern "C" void Rd16Cell(const void*,uintptr_t);
extern "C" void Rd16Resolved(uintptr_t);
extern "C" bool Rd16Selected()
{
    static_assert(sizeof(InterfaceDispatchCell)==16,"ARM64 dispatch cell");
    return UseCachedInterfaceDispatch();
}
#endif
'''+a)
    a='    BYTE* indcell = pMgr->GenerateStubIndirection(addr, token, pResolver != NULL);'
    s=once(s,a,a+'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
    if (!UseCachedInterfaceDispatch() || addr!=(PCODE)RhpInitialInterfaceDispatch) abort();
    Rd16Cell(indcell,addr);
#endif''')
    a='    target = CachedInterfaceDispatchResolveWorker(&callSite, protectedObj, representativeToken);'
    return once(s,a,a+'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
    Rd16Resolved(target);
#endif''')
def bank(s):
    s=s.replace('Alpha015','Alpha016')
    s=s.replace('CoreCLR: prestub returning','CoreCLR: dispatch returning')
    a='extern "C" void Rd15SetupBegin(){'
    s=once(s,a,'''extern "C" bool Rd16Selected();
extern "C" bool Rd16AtomicProbe();
extern "C" void Rd16Pair(const void* p){
    Rd15Gate();
    rd12::require(p && !((uintptr_t)p&15) && rd12::perm((uintptr_t)p,16,Perm_Rw),
                  "BLOCKED: CID pair alignment or data permissions");
}
extern "C" void Rd16Cell(const void* cell,uintptr_t stub){
    Rd16Pair(cell);
    uintptr_t actual=0;
    memcpy(&actual,cell,sizeof actual);
    rd12::require(stub && actual==stub && rd12::perm(stub,4,Perm_Rx),
                  "BLOCKED: initial CID target");
    WaylithStartupTrace("CID: initial static dispatch cell verified RW and helper RX");
}
extern "C" void Rd15Dispatch(uintptr_t);
extern "C" void Rd16Resolved(uintptr_t target){
    Rd15Gate();
    rd12::require(target && !(target&3) && rd12::perm(target,4,Perm_Rx),
                  "BLOCKED: CID resolved target permission");
    Rd15Dispatch(target);
    WaylithStartupTrace("CID: slow resolver returned RX target");
}
'''+a)
    a='    WaylithStartupTrace("CoreCLR: entering original AppContext.Setup call site");'
    return once(s,a,'''    require(Rd16Selected(),"BLOCKED: cached dispatch was not selected");
    WaylithStartupTrace("CID: selected; testing aligned CAS128");
    require(Rd16AtomicProbe(),"BLOCKED: CID atomic pair test");
    WaylithStartupTrace("CID: atomic success and mismatch readback PASS");
'''+a)
patch('clrfeatures.cmake',features)
patch('vm/eeconfig.cpp',config)
patch('runtime/CachedInterfaceDispatch.cpp',atomic)
patch('vm/virtualcallstub.cpp',dispatch)
patch('pal/tests/libnx/host/bank.h',bank)
patch('pal/tests/libnx/host/main.cpp',lambda s:s.replace('alpha015','alpha016').replace('Alpha015','Alpha016'))
patch('pal/tests/libnx/host/alpha_journal.h',lambda s:once(s,'Boot: Waylith alpha015 timestamp=','Boot: Waylith alpha016 timestamp='))
patch('pal/src/map/libnx/mapping.cpp',lambda s:s.replace('waylith-alpha015-fixtures/','waylith-alpha016-fixtures/'))
subprocess.check_call(['git','-C',str(r),'diff','--check'])
