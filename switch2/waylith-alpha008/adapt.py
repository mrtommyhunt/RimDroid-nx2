#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Reserve-only PAL compatibility and audited startup checkpoints; no JIT enablement."""
from pathlib import Path
import sys, subprocess
r=Path(sys.argv[1]); here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-alpha007/adapt.py"),str(r)])
def once(s,a,b):
    assert s.count(a)==1, (a,s.count(a))
    return s.replace(a,b)
def edit(path,fn):
    p=r/path; p.write_text(fn(p.read_text()))
def trace(label):
    return '    RD_A8_TRACE("'+label+'");'
def add_trace(s, anchor, label, after=False):
    indent=anchor[:len(anchor)-len(anchor.lstrip())]
    line=indent+trace(label).strip()
    return once(s,anchor,anchor+'\n'+line if after else line+'\n'+anchor)
def traced(s, anchors):
    # Pinned MIT source; weak callback already used by Alpha007.
    s=once(s,'#include "common.h"','#include "common.h"\n#if defined(TARGET_LIBNX) && !defined(DACCESS_COMPILE)\nextern "C" void WaylithStartupTrace(const char*) __attribute__((weak));\n#define RD_A8_TRACE(x) do { if (WaylithStartupTrace) WaylithStartupTrace(x); } while (0)\n#else\n#define RD_A8_TRACE(x) ((void)0)\n#endif')
    for anchor,label,*after in anchors:
        s=add_trace(s,anchor,label,bool(after))
    return s
def appdomain(s):
    anchors=[]
    for name in ('PrecodeStubManager','JumpStubStubManager','RangeSectionStubManager','ILStubManager','InteropDispatchStubManager','StubLinkStubManager','TailCallStubManager','CallCountingStubManager'):
        anchors.append(('    '+name+'::Init();','SystemDomain Attach: '+name))
    anchors.extend([
      ('    m_SystemDomainCrst.Init(CrstSystemDomain, (CrstFlags)(CRST_REENTRANCY | CRST_TAKEN_DURING_SHUTDOWN));','SystemDomain Attach: locks'),
      ('    m_pSystemDomain = new (&g_pSystemDomainMemory[0]) SystemDomain();','SystemDomain Attach: placement construction / GlobalLoaderAllocator Init'),
      ('    AppDomain::Create();','SystemDomain Attach: AppDomain Create'),
      ('    ReJitManager::InitStatic();','SystemDomain Attach: ReJitManager InitStatic'),
      ('    NewHolder<AppDomain> pDomain(new AppDomain());','AppDomain Create: allocation'),
      ('    pDomain->Init();','AppDomain Create: Init'),
      ('    pDomain->CreateDefaultBinder();','AppDomain Create: default binder'),
      ('    m_pTheAppDomain = pDomain.Extract();','AppDomain Create: publish'),
      ('    m_JITLock.Init(CrstJit, CrstFlags(CRST_REENTRANCY | CRST_UNSAFE_SAMELEVEL));','AppDomain Init: locks'),
      ('    m_AssemblyCache.Init(&m_DomainCacheCrst, GetHighFrequencyHeap());','AppDomain Init: assembly cache'),
      ('    m_handleStore = GCHandleUtilities::GetGCHandleManager()->GetGlobalHandleStore();','AppDomain Init: global handle store'),
      ('    m_typeIDMap.Init();','AppDomain Init: type ID map'),
      ('    GetLoaderAllocator()->InitVirtualCallStubManager();','AppDomain Init: virtual call stub manager'),
      ('} // AppDomain::Init','AppDomain Init: returned')])
    s=traced(s,anchors)
    return once(s,'    if (!m_handleStore)\n    {\n        COMPlusThrowOM();','    if (!m_handleStore)\n    {\n        RD_A8_TRACE("OOM: AppDomain Init global handle store null");\n        COMPlusThrowOM();')
edit('src/coreclr/vm/appdomain.cpp',appdomain)
def loader(s):
    s=traced(s,[
       ('    BYTE * initReservedMem = (BYTE*)ExecutableAllocator::Instance()->Reserve(dwTotalReserveMemSize);','LoaderAllocator Init: reserve combined heaps'),
       ('    m_InitialReservedMemForLoaderHeaps = initReservedMem;','LoaderAllocator Init: combined reserve returned'),
       ('    m_ILStubCache.Init(this);','LoaderAllocator Init: IL stub cache'),
       ('    NewHolder<VirtualCallStubManager> pMgr(new VirtualCallStubManager());','LoaderAllocator: allocate virtual call stub manager'),
       ('    pMgr->Init(this);','LoaderAllocator: initialize virtual call stub manager')])
    return once(s,'    if (initReservedMem == NULL)\n        COMPlusThrowOM();','    if (initReservedMem == NULL)\n    {\n        RD_A8_TRACE("OOM: LoaderAllocator Init combined reserve null");\n        COMPlusThrowOM();\n    }')
edit('src/coreclr/vm/loaderallocator.cpp',loader)
def vsd(s):
    s=traced(s,[('        initReservedMem = (BYTE*)ExecutableAllocator::Instance()->Reserve(dwTotalReserveMemSize);','VirtualCallStubManager Init: reserve indirection/cache heaps')])
    assert s.count('        if (initReservedMem == NULL)\n            COMPlusThrowOM();') == 2
    return s.replace('        if (initReservedMem == NULL)\n            COMPlusThrowOM();','        if (initReservedMem == NULL)\n        {\n            RD_A8_TRACE("OOM: VirtualCallStubManager Init reserve null");\n            COMPlusThrowOM();\n        }')
edit('src/coreclr/vm/virtualcallstub.cpp',vsd)
def heap(s):
    # utilcode does not use common.h; trace null returns only to avoid SD churn.
    a='BOOL UnlockedLoaderHeap::CommitPages(void* pData, size_t dwSizeToCommitPart)'
    s=once(s,a,'extern "C" void WaylithStartupTrace(const char*) __attribute__((weak));\n'+a)
    s=once(s,'    if (pTemp == NULL)\n    {\n        return FALSE;','    if (pTemp == NULL)\n    {\n        if (WaylithStartupTrace) WaylithStartupTrace("OOM: UnlockedLoaderHeap CommitPages null");\n        return FALSE;')
    return once(s,'            _ASSERTE(!"Unable to reserve memory range for a loaderheap");','            if (WaylithStartupTrace) WaylithStartupTrace("OOM: UnlockedLoaderHeap reserve null");\n            _ASSERTE(!"Unable to reserve memory range for a loaderheap");')
edit('src/coreclr/utilcode/loaderheap.cpp',heap)
def startup(s):
    for anchor,label in [('        COMDelegate::Init();','EE COMDelegate Init'),('        ExecutionManager::Init();','EE ExecutionManager Init')]:
        s=once(s,anchor,'        if (WaylithStartupTrace) WaylithStartupTrace("'+label+'");\n'+anchor)
    for anchor,label in [('        SystemDomain::Attach();','EE SystemDomain Attach returned'),('        JitHost::Init();','EE JitHost Init returned')]:
        s=once(s,anchor,anchor+'\n        if (WaylithStartupTrace) WaylithStartupTrace("'+label+'");')
    return s
edit('src/coreclr/vm/ceemain.cpp',startup)
def allocator(s):
    a='            g_isWXorXEnabled = false;\n            return true;'
    s=once(s,a,'            if (WaylithStartupTrace) WaylithStartupTrace("ExecutableAllocator: upstream double mapper unavailable; reservation-only fallback, executable guards remain armed");\n'+a)
    # Regression uses real PAL after PAL startup, only on fallback. No execution.
    a='            g_isWXorXEnabled = false;\n            return true;'
    s=once(s,a,'''            g_isWXorXEnabled = false;
#if defined(TARGET_LIBNX)
            // Test the exact reservation flag used by Reserve(), not a synthetic allocator.
            constexpr size_t probeSize = 65536;
            void* probe = ClrVirtualAlloc(NULL, probeSize, MEM_RESERVE | MEM_RESERVE_EXECUTABLE, PAGE_NOACCESS);
            if (!probe) {
                if (WaylithStartupTrace) WaylithStartupTrace("FAIL: reserve-only PAL hint probe");
                return false;
            }
            bool ok = (reinterpret_cast<uintptr_t>(probe) % probeSize == 0) &&
                ClrVirtualAlloc(probe, 4096, MEM_COMMIT, PAGE_READWRITE) == probe;
            if (ok) {
                *static_cast<volatile BYTE*>(probe) = 42;
                ok = *static_cast<volatile BYTE*>(probe) == 42;
            }
            MEMORY_BASIC_INFORMATION info{};
            ok = (VirtualQuery(probe, &info, sizeof(info)) == sizeof(info) &&
                  info.State == MEM_COMMIT && info.Protect == PAGE_READWRITE) && ok;
            // Direct executable commits and promotion must stay rejected.
            ok = (ClrVirtualAlloc(probe, 4096, MEM_COMMIT, PAGE_EXECUTE_READWRITE) == NULL) && ok;
            DWORD old = 0;
            ok = (!VirtualProtect(probe, 4096, PAGE_EXECUTE_READ, &old)) && ok;
            ok = (ClrVirtualFree(probe, 0, MEM_RELEASE) != FALSE) && ok;
            if (WaylithStartupTrace) WaylithStartupTrace(ok ? "PASS: reserve-only PAL hint, RW data, RX rejected, release" : "FAIL: reserve-only PAL hint regression");
            if (!ok) return false;
#endif
            return true;''')
    return s
edit('src/coreclr/utilcode/executableallocator.cpp',allocator)
def pal(s):
    a='    uintptr_t start; size_t bytes;\n    if (!PageRange(address, size, start, bytes) ||'
    s=once(s,a,'''    // MEM_RESERVE_EXECUTABLE is a PAL placement hint here, not permission.
    // Only anonymous NOACCESS reservation is eligible; no fixed address,
    // combined commit, RX, RWX or broader flag acceptance.
    const bool nearHint = allocationType == (MEM_RESERVE | MEM_RESERVE_EXECUTABLE) &&
                          address == nullptr && protect == PAGE_NOACCESS;
    if (nearHint) allocationType = MEM_RESERVE;
    uintptr_t start; size_t bytes;
    if (!PageRange(address, size, start, bytes) ||''')
    s=once(s,'        void* base = nxvm_reserve(bytes, Page);','''        void* base = nxvm_reserve(bytes, nearHint ? 65536 : Page);
        if (LibnxRuntimeDiagnostic && (nearHint || !base)) {
            char message[160];
            snprintf(message, sizeof(message), "PAL reserve hint=%d bytes=%zu align=%zu result=%p", int(nearHint), bytes, size_t(nearHint ? 65536 : Page), base);
            LibnxRuntimeDiagnostic(message);
        }''')
    s=once(s,'        if (isNew && !Release(region)) abort();','''        if (LibnxRuntimeDiagnostic) {
            char message[160];
            snprintf(message, sizeof(message), "OOM: PAL nxvm_commit addr=%p bytes=%zu", reinterpret_cast<void*>(start), bytes);
            LibnxRuntimeDiagnostic(message);
        }
        if (isNew && !Release(region)) abort();''')
    return s
edit('src/coreclr/pal/src/map/libnx/virtual.cpp',pal)
def gc(s):
    return once(s,'    return size ? nxvm_reserve(size, alignment ? alignment : 4096) : nullptr;', '''    void* result = size ? nxvm_reserve(size, alignment ? alignment : 4096) : nullptr;
    if (LibnxRuntimeDiagnostic) {
        auto stats = nxvm_stats();
        char message[220];
        snprintf(message, sizeof(message), "GCReserve result=%p size=%zu pool=%zu committed=%zu reserved=%zu svc=%x poisoned=%d",
                 result, size, stats.capacity, stats.committed, stats.reserved, stats.last_svc_error, stats.poisoned);
        LibnxRuntimeDiagnostic(message);
    }
    return result;''')
edit('src/coreclr/gc/libnx/gcenv.libnx.cpp',gc)
edit('src/coreclr/pal/src/map/libnx/mapping.cpp',lambda s:s.replace('waylith-alpha007-fixtures/','waylith-alpha008-fixtures/'))
edit('src/coreclr/pal/tests/libnx/host/main.cpp',lambda s:s.replace('Alpha007','Alpha008').replace('alpha007','alpha008'))
edit('src/coreclr/pal/tests/libnx/host/alpha_journal.h',lambda s:once(s,'Boot: Waylith alpha007 timestamp=','Boot: Waylith alpha008 timestamp='))
s=(r/'src/coreclr/utilcode/executableallocator.cpp').read_text()
for name in ('Commit executable','MapRW','AllocateThunksFromTemplate'):
    assert s.count('WaylithStopExecutable("BLOCKED: ExecutableAllocator::'+name+'");')==1
assert 'Waylith: unowned protection change blocked' in (r/'src/coreclr/pal/src/map/libnx/virtual.cpp').read_text()
subprocess.check_call(["git","-C",str(r),"diff","--check"])
