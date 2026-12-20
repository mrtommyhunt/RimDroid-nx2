# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys,subprocess,shutil
here=Path(__file__).resolve().parent
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
def once(s,a,b):
    if s.count(a)!=1:raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def before(s,a,b):
    return once(s,a,guard+b+'\n#endif\n'+a)
def imports(s):
    a='    VOID PInvokeLink(PInvokeMethodDesc *pMD)'
    s=before(s,a,'extern "C" const void* Rd33BindVM(PInvokeMethodDesc*);')
    a='            LPVOID pvTarget = (LPVOID)PInvokeOverride::GetMethodImpl(pMD->GetLibNameRaw(), pMD->GetEntrypointName());'
    s=before(s,a,'''            if(const void* unavailable=Rd33BindVM(pMD)){
                pMD->SetPInvokeTarget(const_cast<void*>(unavailable));
                return;
            }''')
    a='PCODE PInvoke::GetStubForILStub(PInvokeMethodDesc* pNMD, MethodDesc** ppStubMD, DWORD dwStubFlags)'
    s=before(s,a,'''extern "C" bool Rd33EnterVM(PInvokeMethodDesc*,MethodDesc*);
extern "C" void Rd33End(const void*);
struct Rd33Call {
    MethodDesc* stub;
    Rd33Call(PInvokeMethodDesc* owner,MethodDesc* target)
        :stub(Rd33EnterVM(owner,target)?target:nullptr){}
    ~Rd33Call(){if(stub)Rd33End(stub);}
};''')
    return before(s,'        pStub = JitILStub(*ppStubMD);','        Rd33Call interopScope(pNMD,*ppStubMD);')
def jit(s):
    a='static bool Rd19CheckModule(MethodDesc* method){'
    s=once(s,a,(here/'vm.inc').read_text()+a)
    a='    if(mod->IsSystem())return true;'
    s=once(s,a,a+'''
    if(method->IsILStub() && method->IsDynamicMethod() && method->GetMemberDef()==0x06000000)
        return Rd33Valid(method,mod);''')
    a='(m_pMethodBeingCompiled->IsLCGMethod()?8u:0u),rdStart'
    return once(s,a,'''(m_pMethodBeingCompiled->IsLCGMethod()?8u:0u) |
        (m_pMethodBeingCompiled->IsILStub() && !m_pMethodBeingCompiled->GetModule()->IsSystem() &&
         Rd33Valid(m_pMethodBeingCompiled,m_pMethodBeingCompiled->GetModule())?16u:0u),rdStart''')
def catalog(s):
    a='extern "C" bool Rd22Authorize('
    return once(s,a,'''extern "C" const char* Rd33Image(const void* data,size_t n,unsigned token){
    unsigned row=token&0xffffff;
    if((token>>24)!=6 || !row || !data || !rd22Size(n) || !query(data,n,Perm_R))return nullptr;
    int id=rd22Match(data,n);
    if(id<0 || row>rd22Files[id].rows)return nullptr;
    return rd22Files[id].name;
}
'''+a)
def hostbank(s):
    a='    if(kindNow & 8u)WaylithStartupTrace('
    s=once(s,a,'    if(kindNow==22)WaylithStartupTrace("Alpha033 verified interop stub published");\n'+a)
    return s+'\n'+(here/'host.inc').read_text()
if __name__=='__main__':
    r=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha032/adapt.py'),str(r)])
    core=r/'src/coreclr'
    vm=core/'vm'
    host=core/'pal/tests/libnx/host'
    maps=core/'pal/src/map/libnx'
    for name in ['interop.h','ledger.h']:shutil.copyfile(here/name,host/name)
    for path,fn in [(vm/'dllimport.cpp',imports),(vm/'jitinterface.cpp',jit),(maps/'catalog.h',catalog),(host/'bank.h',hostbank)]:
        path.write_text(fn(path.read_text()))
    for path in [*host.glob('*.h'),*host.glob('*.cpp'),maps/'mapping.cpp']:
        s=path.read_text()
        path.write_text(s.replace('waylith-alpha032-fixtures','waylith-alpha033-fixtures').replace('Waylith alpha032','Waylith alpha033').replace('Alpha032 X:','Alpha033 X:'))
    subprocess.check_call(['git','-C',str(r),'diff','--check'])
