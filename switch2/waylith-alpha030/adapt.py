# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess, sys, shutil
here=Path(__file__).resolve().parent
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
def once(s,a,b):
    if s.count(a)!=1:raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def before(s,a,b):
    return once(s,a,guard+b+'\n#endif\n'+a)

def handles(s):
    a='extern "C" void QCALLTYPE ModuleHandle_GetDynamicMethod('
    s=before(s,a,'''extern "C" bool Rd30CanRoot();
extern "C" void Rd30Register(const void*,const void*,const void*);''')
    a='        result.Set(pNewMD->AllocateStubMethodInfo());'
    return before(s,a,'''        // Preserve the original weak handle semantics. An extra, bounded GC root
        // keeps the resolver, MethodDesc and JIT metadata live for the launch.
        if (!pModule->GetLoaderAllocator()->IsCollectible() && Rd30CanRoot())
        {
            OBJECTHANDLE root = AppDomain::GetCurrentDomain()->CreateStrongHandle(resolver.Get());
            Rd30Register(pNewMD,pNewMD->GetModule(),root);
        }''')

def code(s):
    a='extern "C" void* Rd12Reserve(size_t);'
    s=once(s,a,a+'\nextern "C" void Rd30Check(const void*,const void*,bool,unsigned);')
    a='    CodeHeapRequestInfo requestInfo(pMD);'
    s=once(s,a,a+'\n'+guard+'''    if (requestInfo.IsDynamicDomain() && std::is_same<TCodeHeader,CodeHeader>::value)
    {
        Rd30Check(pMD,pMD->GetModule(),!requestInfo.IsCollectible() && pMD->IsLCGMethod()
            && pMD->IsDynamicMethod() && !pMD->IsILStub(),pMD->GetMemberDef());
        // Use the existing loader heap only for this allocation. Its header lives
        // separately from code and its bytes go through Rd12Method/Rd12Finish.
        requestInfo.m_isDynamicDomain=false;
    }
#endif''')
    a='        void** recordedCodePtr = pMD->IsLCGMethod()'
    return once(s,a,guard+'''        // Loader-heap PCs must never enter HostCodeHeap's free list.
        void** recordedCodePtr = requestInfo.IsDynamicDomain()
#else
'''+a+'\n#endif')

def jit(s):
    a='static bool Rd19CheckModule(MethodDesc* method){'
    s=once(s,a,'''extern "C" void Rd30Check(const void*,const void*,bool,unsigned);
'''+a+'''
    if(method->IsLCGMethod()){
        Rd30Check(method,method->GetModule(),method->IsDynamicMethod() && !method->IsILStub(),method->GetMemberDef());
        return true;
    }''')
    a='(m_pMethodBeingCompiled->IsILStub()?4u:0u),rdStart'
    return once(s,a,'''(m_pMethodBeingCompiled->IsILStub()?4u:0u) |
        (m_pMethodBeingCompiled->IsLCGMethod()?8u:0u),rdStart''')

def bank(s):
    a='published.store(ledger.count,std::memory_order_release);'
    return once(s,a,a+'''
    if(kindNow & 8u)WaylithStartupTrace("Alpha030 dynamic method published after RX and unwind checks");''')+r'''
#include "rd30dynamic.h"
static Rd30Registry rd30;
extern "C" bool Rd30CanRoot(){
    if(!rd12::mine())return false;
    if(!rd22Game || !rd18.started || !rd18.module)return false;
    Rd15Gate();
    rd12::require(rd30.count<Rd30Registry::limit,"BLOCKED: Alpha030 dynamic resolver root limit");
    return true;
}
extern "C" void Rd30Register(const void* method,const void* module,const void* root){
    rd12::require(Rd30CanRoot() && rd30.add(method,module,root),"BLOCKED: Alpha030 invalid dynamic resolver");
    fprintf(output,"Alpha030 dynamic resolver rooted %zu/%zu method=%p module=%p\n",
        rd30.count,size_t(Rd30Registry::limit),method,module);
    fflush(output);
}
extern "C" void Rd30Check(const void* method,const void* module,bool valid,unsigned token){
    Rd15Gate();
    rd12::require(rd12::mine() && rd22Game && rd18.started && rd18.module && valid &&
        token==0x06000000 && rd30.contains(method,module),"BLOCKED: Alpha030 unregistered dynamic method or token");
    WaylithStartupTrace("Alpha030 registered dynamic method verified");
}
'''

if __name__=='__main__':
    r=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha028/adapt.py'),str(r)])
    core=r/'src/coreclr'
    for name,fn in [('runtimehandles.cpp',handles),('codeman.cpp',code),('jitinterface.cpp',jit)]:
        path=core/'vm'/name
        path.write_text(fn(path.read_text()))
    pal=core/'pal'
    host=pal/'tests/libnx/host'
    mapper=pal/'src/map/libnx'
    for path in [*host.glob('*.h'),*host.glob('*.cpp'),mapper/'mapping.cpp',mapper/'catalog.h']:
        old=path.read_text()
        s=old.replace('alpha028','alpha030').replace('Alpha028','Alpha030')
        if path.name=='bank.h':s=bank(s)
        if old!=s:path.write_text(s)
    shutil.copyfile(here/'dynamic.h',host/'rd30dynamic.h')
    shutil.copyfile(here/'ledger.h',host/'ledger.h')
    subprocess.check_call(['git','-C',str(r),'diff','--check'])
