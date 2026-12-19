#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys,subprocess,shutil
here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha017/adapt.py'),str(r)])
root=r/'src/coreclr'
host=root/'pal/tests/libnx/host'
shutil.copyfile(here/'probe.h',host/'probe.h')
def once(s,a,b):
    if s.count(a)!=1: raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def patch(path,fn):
    path.write_text(fn(path.read_text()))
def guard(body):
    return '#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'+body+'\n#endif\n'
def cor(s):
    a='HRESULT CorHost2::ExecuteAssembly(DWORD dwAppDomainId,'
    s=once(s,a,guard('extern "C" void Rd18Loaded(const void*,const void*,size_t);\nextern "C" void Rd18Stage(unsigned);')+a)
    a='    Assembly *pAssembly = AssemblySpec::LoadAssembly(pwzAssemblyPath);\n\n#if defined(FEATURE_MULTICOREJIT)'
    s=once(s,a,guard('    Rd18Stage(0);')+a.split('\n')[0]+'\n'+guard('''    auto* rdLayout=pAssembly->GetPEAssembly()->GetLoadedLayout();
    if(!rdLayout || rdLayout->IsMapped()) abort();
    Rd18Loaded(pAssembly->GetModule(),rdLayout->GetBase(),rdLayout->GetSize());''')+'\n#if defined(FEATURE_MULTICOREJIT)')
    a='        arguments = SetCommandLineArgs(pwzAssemblyPath, argc, argv);'
    return once(s,a,guard('        Rd18Stage(1);')+a+'\n'+guard('        Rd18Stage(2);').rstrip())
def jit(s):
    a='extern "C" void Rd12Finish(void*,const void*,size_t);'
    s=once(s,a,a+'\nextern "C" bool Rd18Method(const void*,unsigned);')
    a='        Rd12Finish(m_CodeHeader,m_CodeHeaderRW,m_codeWriteBufferSize);'
    s=once(s,a,'''        const bool rd18Allowed=m_pMethodBeingCompiled->GetModule()->IsSystem() ||
            Rd18Method(m_pMethodBeingCompiled->GetModule(),m_pMethodBeingCompiled->GetMemberDef());
        if(!rd18Allowed) abort();
'''+a)
    return once(s,'m_pMethodBeingCompiled->GetModule()->IsSystem() && !rdHeader','(m_pMethodBeingCompiled->GetModule()->IsSystem() || Rd18Method(m_pMethodBeingCompiled->GetModule(),m_pMethodBeingCompiled->GetMemberDef())) && !rdHeader')
def mapper(s):
    s=s.replace('waylith-alpha017-fixtures','waylith-alpha018-fixtures').replace('waylith-alpha002-runtime','waylith-alpha018-runtime')
    s=once(s,'ca9bbf4d539a7032a7d66290d7ffcb93e6f93f6e8864acc8dade210af8ed38b3','7c1385c287f5bebecb2592e692f6ba776b19f7f8249ead7aef109145e886cf40')
    for a in ['size==4608?', 'bytes!=4608)', '5167104,4608}']:s=once(s,a,a.replace('4608','4096'))
    a='  report("Runtime partial unmap rejected",NativeUnmap(view,P)==-1);'
    s=once(s,a,'''  if(n>P)report("Runtime partial unmap rejected",NativeUnmap(view,P)==-1);
  else report("Single page overlong unmap rejected",NativeUnmap(view,2*P)==-1);''')
    a='extern "C" int WaylithRuntimeSnapshot(FILE* out){'
    return once(s,a,'''extern "C" bool Rd18Verify(const void* data,size_t n){
 return data && n==4096 && query(data,n,Perm_R) && alphaKnownRuntime(data,n);
}
'''+a)
def bank(s):
    return s.replace('Alpha017','Alpha018').replace('only CoreLib Setup window permitted','bounded Setup and verified probe windows').replace('outside Setup','outside authorized windows')+'''
#include "probe.h"
static Rd18Probe rd18;
extern "C" bool Rd18Verify(const void*,size_t);
extern "C" void Rd18Stage(unsigned n){
    Rd15Gate();
    rd12::require(rd18.started && n<=2,"BLOCKED: unexpected assembly execution");
    static const char* stages[]={"Probe: entering LoadAssembly","Probe: setting arguments","Probe: entering ExecuteMainMethod"};
    WaylithStartupTrace(stages[n]);
}
extern "C" void Rd18Loaded(const void* module,const void* base,size_t bytes){
    Rd15Gate();
    fprintf(output,"Probe loaded image bytes=%zu base=%p\\n",bytes,base);
    rd12::require(rd18.bind(module,Rd18Verify(base,bytes)),"BLOCKED: Probe image identity or RO permission");
    WaylithStartupTrace("Probe: loaded flat module SHA256 and RO verified");
}
extern "C" bool Rd18Method(const void* module,unsigned token){
    Rd15Gate();
    rd12::require(rd18.allow(module,token),"BLOCKED: unexpected non-CoreLib JIT method");
    WaylithStartupTrace(token==0x06000002?"Probe: Main JIT approved":"Probe: Answer JIT approved");
    return true;
}
'''
def main(s):
    s=s.replace('alpha017','alpha018').replace('Alpha017','Alpha018').replace('waylith-alpha002-runtime','waylith-alpha018-runtime')
    i=s.index('            output=nullptr;',s.index('const bool ok=rd17.complete'))
    j=s.index('            // Keep RX',i)
    return s[:i]+'''            bool pass=false;
            if(ok){
                using namespace rd12;
                require(!active && !rd18.started && mine() && phase.load()==9 &&
                        published.load()==ledger.count,"BLOCKED: probe transition");
                rd18.started=true;
                active=true;
                Rd15Gate();
                WaylithStartupTrace("Probe: calling coreclr_execute_assembly");
                unsigned answer=~0u;
                const int hr=coreclr_execute_assembly(host,domain,0,nullptr,
                    "/switch/waylith-alpha018-runtime/Probe.dll",&answer);
                Rd15Gate();
                active=false;
                fprintf(waylith,"Probe HRESULT=0x%08x managed exit=%u methods=%zu stubs=%zu\\n",
                        (unsigned)hr,answer,ledger.count,islands.end/16);
                pass=rd18.success(hr,answer) && phase.load()==9 && published.load()==ledger.count;
                WaylithStartupTrace(pass?"CoreCLR: managed Probe.Main returned 42 PASS":"Probe: execution incomplete or unexpected result");
            }
            output=nullptr;
            alphaEnd(waylith,pass?"Probe complete; no game execution":"Initialization or Probe incomplete; no game");
'''+s[j:]
patch(root/'vm/corhost.cpp',cor)
patch(root/'vm/jitinterface.cpp',jit)
patch(root/'pal/src/map/libnx/mapping.cpp',mapper)
patch(host/'bank.h',bank)
patch(host/'main.cpp',main)
patch(host/'ledger.h',lambda s:once(s,'limit=32','limit=96'))
patch(host/'alpha_journal.h',lambda s:once(s,'Boot: Waylith alpha017 timestamp=','Boot: Waylith alpha018 timestamp='))
subprocess.check_call(['git','-C',str(r),'diff','--check'])
