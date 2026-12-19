#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess, sys
r=Path(sys.argv[1])
here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha009/adapt.py'),str(r)])
def once(s,a,b):
    assert s.count(a)==1,(a,s.count(a))
    return s.replace(a,b)
def edit(path,fn):
    p=r/'src/coreclr'/path
    p.write_text(fn(p.read_text()))
def precode(s):
    a='InterleavedLoaderHeapConfig s_fixupStubPrecodeHeapConfig;'
    s=once(s,a,a+'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
extern "C" bool WaylithIsFixupConfig(const InterleavedLoaderHeapConfig* c)
{
    static_assert(sizeof(FixupPrecodeData)==24 && offsetof(FixupPrecodeData,Target)==0 &&
                  offsetof(FixupPrecodeData,MethodDesc)==8 &&
                  offsetof(FixupPrecodeData,PrecodeFixupThunk)==16 &&
                  FixupPrecode::CodeSize==24 && FixupPrecode::FixupCodeOffset==8, "Fixup ABI");
    return c==&s_fixupStubPrecodeHeapConfig && !c->Template &&
        c->CodePageGenerator==FixupPrecode::GenerateCodePage &&
        c->DataPageGenerator==FixupPrecode::GenerateDataPage &&
        c->StubSize==24 && GetStubCodePageSize()==0x4000;
}
#endif''')
    a='InterleavedLoaderHeapConfig s_stubPrecodeHeapConfig;'
    s=once(s,a,a+'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
static void (*rdGenerator)(uint8_t*,uint8_t*,size_t) = nullptr;
extern "C" bool WaylithIsStubConfig(const InterleavedLoaderHeapConfig* c)
{
    return c == &s_stubPrecodeHeapConfig && rdGenerator &&
        c->CodePageGenerator == rdGenerator && !c->DataPageGenerator &&
        !c->Template && c->StubSize == 24 && GetStubCodePageSize() == 0x4000;
}
#endif''')
    a='    InitializeLoaderHeapConfig(&s_stubPrecodeHeapConfig, StubPrecode::CodeSize, (void*)StubPrecodeCodeTemplate, StubPrecode::GenerateCodePage, NULL);'
    return once(s,a,a+'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
    rdGenerator = StubPrecode::GenerateCodePage;
#endif''')
def heap(s):
    a='UnlockedInterleavedLoaderHeap::UnlockedInterleavedLoaderHeap('
    s=once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
extern "C" bool WaylithIsStubConfig(const InterleavedLoaderHeapConfig*);
extern "C" bool WaylithIsFixupConfig(const InterleavedLoaderHeapConfig*);
extern "C" void* WaylithStubBank(void (*)(uint8_t*,uint8_t*,size_t),void (*)(uint8_t*,size_t));
extern "C" bool WaylithOwnsStubBank(void*);
#endif
'''+a)
    a='            ExecutableAllocator::Instance()->Release(pVirtualAddress);'
    s=once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
            // Process-owned banks cannot be retired while callers may exist.
            if (!WaylithOwnsStubBank(pVirtualAddress))
#endif
    '''+a)
    a='    if (m_pConfig->Template != NULL)\n    {\n        ThunkMemoryHolder'
    return once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64)
    if (WaylithIsStubConfig(m_pConfig) || WaylithIsFixupConfig(m_pConfig))
    {
        const size_t bank = GetStubCodePageSize();
        if (!IsExecutable() || dwMinSize != 24 || m_dwGranularity != 24)
            return FALSE;
        NewHolder<LoaderHeapBlock> block = new (nothrow) LoaderHeapBlock;
        if (!block) return FALSE;
        BYTE* base = static_cast<BYTE*>(WaylithStubBank(m_pConfig->CodePageGenerator,m_pConfig->DataPageGenerator));
        if (!base) return FALSE;
        // A failed AddRange leaves this bounded bank pinned and unreachable.
        if (m_pRangeList && !m_pRangeList->AddRange(base, base + 2*bank, (void*)this))
            return FALSE;
        block->dwVirtualSize = 2*bank;
        block->pVirtualAddress = base;
        block->pNext = m_pFirstBlock;
        block->m_fReleaseMemory = FALSE;
        m_pFirstBlock = block.Extract();
        m_dwTotalAlloc += 2*bank;
        m_pAllocPtr = base;
        m_pPtrToEndOfCommittedRegion = base + bank;
        m_pEndReservedRegion = base + 2*bank;
        return TRUE;
    }
#endif
'''+a)
def mapper(s):
    s='#include "waylith_fixup.h"\n'+s
    assert s.count('waylith-alpha009-fixtures/')==2
    s=s.replace('waylith-alpha009-fixtures/','waylith-alpha011-fixtures/')
    s=once(s,'Record slots[32]{};', '''void* rdBanks[8]{};
bool rdPinned(const void* p){
    for(auto b:rdBanks) if(b && b==p)return true;
    return false;
}
Record slots[32]{};''')
    s=once(s,'if(!r)return err(ENOTSUP);unmap(*r);return 0;', 'if(!r||rdPinned(addr))return err(ENOTSUP);unmap(*r);return 0;')
    a='extern "C" int WaylithVerifyTemplate('
    return once(s,a,'''extern "C" bool WaylithOwnsStubBank(void* p){
    Lock lock;
    return rdPinned(p);
}
extern "C" void* WaylithStubBank(void (*generate)(uint8_t*,uint8_t*,size_t),void (*data)(uint8_t*,size_t)){
    constexpr size_t bank=0x4000, bytes=2*bank, stride=24;
    if(!generate)return nullptr;
    if(WaylithStartupTrace)WaylithStartupTrace(data?"FixupPrecode: preparing targets before RX mapping":"StubPrecode: requesting owned RX and RW bank");
    auto* buf=static_cast<uint8_t*>(calloc(1,bytes));
    if(!buf)return nullptr;
    void* result=nullptr;
    {
        Lock lock;
        size_t slot=0;
        while(slot<8 && rdBanks[slot])++slot;
        Record* rec=slot<8?reserve(bytes):nullptr;
        if(rec){
            auto* x=static_cast<uint8_t*>(rec->base);
            generate(buf,x,bank);
            constexpr size_t used=(bank/stride)*stride;
            bool good=false;
            for(size_t i=0;i<stride;i++)good|=buf[i]!=0;
            for(size_t i=stride;i<used;i+=stride)good&=memcmp(buf,buf+i,stride)==0;
            for(size_t i=used;i<bytes;i++)good&=buf[i]==0;
            if(good && data)good=rdPrepareFixup(buf,reinterpret_cast<uintptr_t>(x),bytes,data);
            const KaihenJitImageRange ranges[]={{0,bank,Perm_Rx,0},{bank,bank,Perm_Rw,0}};
            if(good && commit(*rec,buf,ranges,2,MapNone,true)){
                armICacheInvalidate(x,bank);
                if(query(x,bank,Perm_Rx)&&query(x+bank,bank,Perm_Rw)&&
                   !memcmp(x,buf,bytes)){
                    rdBanks[slot]=x;
                    result=x;
                }else unmap(*rec);
            }else release(*rec);
        }
    }
    free(buf);
    if(data && WaylithStartupTrace)WaylithStartupTrace(result?"FixupPrecode: verified 682 targets and RX/RW bank":"FixupPrecode: bank failed or limit reached");
    else if(WaylithStartupTrace)WaylithStartupTrace(result?"StubPrecode: verified process-owned RX/RW bank":"StubPrecode: bank failed or limit reached");
    return result;
}
'''+a)
edit('vm/precode.cpp',precode)
edit('utilcode/interleavedloaderheap.cpp',heap)
(r/'src/coreclr/pal/src/map/libnx/waylith_fixup.h').write_bytes((here/'fixup.h').read_bytes())
edit('pal/src/map/libnx/mapping.cpp',mapper)
edit('pal/tests/libnx/host/main.cpp',lambda s:s.replace('alpha009','alpha011').replace('Alpha009','Alpha011'))
edit('pal/tests/libnx/host/alpha_journal.h',lambda s:once(s,'Boot: Waylith alpha009 timestamp=','Boot: Waylith alpha011 timestamp='))
subprocess.check_call(['git','-C',str(r),'diff','--check'])
