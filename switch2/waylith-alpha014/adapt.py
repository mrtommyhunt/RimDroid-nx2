#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess, sys, shutil
here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha011/adapt.py'),str(r)])
root=r/'src/coreclr'
host=root/'pal/tests/libnx/host'
for name in ['bounds.h','branches.h','metadata.h','bank.h']:
    shutil.copyfile(here/name,host/name)
def once(s,a,b):
    assert s.count(a)==1,(a,s.count(a))
    return s.replace(a,b)
def patch(path,fn):
    p=root/path
    p.write_text(fn(p.read_text()))
def api(s,anchor,body):
    return once(s,anchor,'#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'+body+'\n#endif\n'+anchor)
def heap(s):
    s=api(s,'BOOL ExplicitControlLoaderHeap::CommitPages(', 'extern "C" bool Rd12Commit(void*,size_t);')
    return api(s,'    void *pTemp = ExecutableAllocator::Instance()->Commit(pData,', '''    // Only account pages already mapped RX in the dedicated Jit.
    if (m_fExecutableHeap && Rd12Commit(pData,dwSizeToCommitPart)) return TRUE;''')
def code(s):
    s=api(s,'HeapList* LoaderCodeHeap::CreateCodeHeap(','''extern "C" void* Rd12Reserve(size_t);
extern "C" void Rd12Jump(void*,const void*,void*);
extern "C" bool Rd12Method(void*,size_t);''')
    a='    pBaseAddr = (BYTE *)pInfo->m_pAllocator->GetCodeHeapInitialBlock('
    s=api(s,a,'''    if (!pInfo->IsInterpreted() && !pInfo->IsCollectible() && !loAddr && !hiAddr &&
        allocationSize<=reserveSize)
    {
        pBaseAddr=static_cast<BYTE*>(Rd12Reserve(reserveSize));
        dwSizeAcquiredFromInitialBlock=(DWORD)reserveSize;
    }
    else''')
    a='        ExecutableWriterHolder<BYTE> personalityRoutineWriterHolder(pHp->CLRPersonalityRoutine, 12);'
    old=a+'\n        emitJump(pHp->CLRPersonalityRoutine, personalityRoutineWriterHolder.GetRW(), (void *)ProcessCLRException);'
    s=once(s,old,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
        static_assert(JUMP_ALLOCATE_SIZE==16,"ARM64 jump size");
        alignas(8) BYTE scratch[16]={};
        emitJump(pHp->CLRPersonalityRoutine,scratch,(void*)ProcessCLRException);
        Rd12Jump(pHp->CLRPersonalityRoutine,scratch,(void*)ProcessCLRException);
#else
'''+old+'\n#endif')
    return api(s,'        if (ExecutableAllocator::IsWXORXEnabled()', '''        if (std::is_same<TCodeHeader,CodeHeader>::value &&
            Rd12Method(pCodeHdr,*pAllocatedSize))
        {
            if(requestInfo.IsDynamicDomain()) abort();
            pCodeHdrRW = (TCodeHeader *)new BYTE[*pAllocatedSize]();
        }
        else''')
def jit(s):
    s=api(s,'void CEEJitInfo::recordRelocation(','''extern "C" void Rd13Hot(void*,void*,void*,size_t);
extern "C" void* Rd13ReserveStub(void*,void*,void*,unsigned,int);
extern "C" void Rd13Stage(void*,const void*);''')
    a='    *codeBlockRW = current + writeableOffset;'
    s=once(s,a,a+'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
    Rd13Hot(m_CodeHeaderRW,current,*codeBlockRW,pArgs->hotCodeSize);
#endif''')
    i=s.index('                    jumpStubAddr = ExecutionManager::jumpStub(m_pMethodBeingCompiled,',s.index('case IMAGE_REL_ARM64_BRANCH26:'))
    old=s[i:s.index(';',i)+1]
    s=once(s,old,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
                    static_assert(BACK_TO_BACK_JUMP_ALLOCATE_SIZE==16,"ARM64 jump size");
                    BYTE* slot=static_cast<BYTE*>(Rd13ReserveStub(location,locationRW,target,branchInstr,addlDelta));
                    jumpStubAddr=(TADDR)slot;
                    if (jumpStubAddr<loAddr || jumpStubAddr>hiAddr) abort();
                    alignas(8) BYTE tempStub[16]={};
                    emitBackToBackJump(slot,tempStub,target);
                    Rd13Stage(slot,tempStub);
#else
'''+old+'\n#endif')

    s=api(s,'void CEEJitInfo::WriteCodeBytes()', '''extern "C" void Rd12Finish(void*,const void*,size_t);
extern "C" void Rd14Begin(size_t,uintptr_t,uintptr_t,size_t,size_t,bool);
extern "C" void Rd14Record(uintptr_t,size_t,size_t,size_t,unsigned);
extern "C" void Rd14Map(bool);
extern "C" void Rd14Sync(void*,size_t,bool);
extern "C" void Rd14Stop(uintptr_t);
''')
    a='''        ExecutableWriterHolder<void> codeWriterHolder((void *)m_CodeHeader, m_codeWriteBufferSize);
        memcpy(codeWriterHolder.GetRW(), m_CodeHeaderRW, m_codeWriteBufferSize);'''
    s=once(s,a,'''#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
        Rd12Finish(m_CodeHeader,m_CodeHeaderRW,m_codeWriteBufferSize);
#else
'''+a+'\n#endif')
    a='    NibbleMapSet<CodeHeader>();'
    s=api(s,a,'''    CodeHeader* rdHeader=static_cast<CodeHeader*>(m_CodeHeader);
    TADDR rdStart=rdHeader->GetCodeStartAddress();
#ifndef FEATURE_EH_FUNCLETS
#error Alpha014 requires ARM64 unwind records
#else
    Rd14Begin(m_pMethodBeingCompiled->GetMemberDef(),rdStart,(TADDR)m_theUnwindBlock,
        m_usedUnwindSize,m_usedUnwindInfos,
        !rdHeader->IsStubCodeBlock() && rdHeader->GetMethodDesc()==m_pMethodBeingCompiled &&
        rdHeader->GetGCInfo()!=nullptr && m_usedUnwindInfos==m_totalUnwindInfos &&
        m_usedUnwindSize==m_totalUnwindSize && rdHeader->GetNumberOfUnwindInfos()==m_usedUnwindInfos);
    for (unsigned idx=0;idx<m_usedUnwindInfos;++idx)
    {
        auto fn=rdHeader->GetUnwindInfo(idx);
        size_t limit=(idx+1<m_usedUnwindInfos)?
            RUNTIME_FUNCTION__GetUnwindInfoAddress(rdHeader->GetUnwindInfo(idx+1)):
            (TADDR)m_theUnwindBlock-m_moduleBase+m_usedUnwindSize;
        Rd14Record(m_moduleBase,RUNTIME_FUNCTION__BeginAddress(fn),
            RUNTIME_FUNCTION__GetUnwindInfoAddress(fn),limit,ExecutionManager::GetCLRPersonalityRoutineValue());
    }
#endif''')
    s=once(s,a,a+'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
    Rd14Map(EECodeGenManager::FindMethodCode(rdStart)==rdStart);
#endif''')
    s=api(s,'    return (TADDR)nativeEntry;', '''    Rd14Sync(nativeEntry,sizeOfCode,
        EECodeGenManager::FindMethodCode((TADDR)nativeEntry)==(TADDR)nativeEntry);''')
    return api(s,'            jitInfo.PublishFinalCodeAddress(ret);','            Rd14Stop(ret);\n            abort();')
patch('vm/codeman.cpp',code)
patch('vm/jitinterface.cpp',jit)
patch('utilcode/explicitcontrolloaderheap.cpp',heap)
def main(s):
    a='extern "C" void WaylithStartupTrace(const char* stage){'
    return once(s,a,'extern "C" void WaylithStartupTrace(const char*);\n#include "bank.h"\n'+a).replace('alpha011','alpha014').replace('Alpha011','Alpha014')
patch('pal/tests/libnx/host/main.cpp',main)
patch('pal/tests/libnx/host/alpha_journal.h',lambda s:once(s,'Boot: Waylith alpha011 timestamp=','Boot: Waylith alpha014 timestamp='))
patch('pal/src/map/libnx/mapping.cpp',lambda s:s.replace('waylith-alpha011-fixtures/','waylith-alpha014-fixtures/'))
guards=(root/'utilcode/executableallocator.cpp').read_text()
for name in ('Commit executable','MapRW','AllocateThunksFromTemplate'):
    assert guards.count('WaylithStopExecutable("BLOCKED: ExecutableAllocator::'+name+'");')==1
subprocess.check_call(['git','-C',str(r),'diff','--check'])
