#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys,subprocess,shutil
here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha016/adapt.py'),str(r)])
root=r/'src/coreclr'
host=root/'pal/tests/libnx/host'
shutil.copyfile(here/'progress.h',host/'progress.h')
def once(s,a,b):
    if s.count(a)!=1: raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def patch(path,fn):
    path.write_text(fn(path.read_text()))
def cor(s):
    a='extern "C" void Rd15Returned();'
    s=once(s,a,a+'\nextern "C" void Rd17Checkpoint(unsigned,unsigned);')
    s=once(s,'        Rd15Returned();\n        abort();','        Rd15Returned();')
    for a,step in [('    pDomain->SetNativeDllSearchDirectories(pwzNativeDllSearchDirectories);',2),
                   ('        IfFailThrow(pBinder->SetupBindingPaths(',3),
                   ('    *pAppDomainID=DefaultADID;',4),
                   ('    m_fAppDomainCreated = TRUE;',5)]:
        idarg='*pAppDomainID' if step==5 else '0'
        trace=f'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
    Rd17Checkpoint({step},{idarg});
#endif
'''
        s=once(s,a,a+trace.rstrip() if step==5 else trace.lstrip()+a)
    return s
def bank(s):
    a='extern "C" void Rd15Returned(){'
    s=once(s,a,'''#include "progress.h"
static Rd17Progress rd17;
extern "C" void Rd17Checkpoint(unsigned step,unsigned domain){
    using namespace rd12;
    require(armed.load(std::memory_order_acquire) && startup==threadGetCurHandle() &&
            (unsigned)svcGetCurrentProcessorNumber()==pinned && !active &&
            phase.load()==9 && published.load()==ledger.count && ledger.count &&
            rd17.advance(step,domain),"BLOCKED: invalid post-Setup checkpoint");
    static const char* stages[]={"","CoreCLR: Setup window closed",
        "CoreCLR: applying native search directories","CoreCLR: entering SetupBindingPaths",
        "CoreCLR: binding paths returned","CoreCLR: default domain assigned"};
    WaylithStartupTrace(stages[step]);
}
'''+a)
    return once(s,'''    FILE* log=output;output=nullptr;
    alphaEnd(log,"intentional stop after Setup; no completed coreclr_initialize, Probe or game execution");
    svcExitProcess();
    abort();''','''    Rd17Checkpoint(1,0);''').replace('Alpha016','Alpha017')
def main(s):
    s=s.replace('alpha016','alpha017').replace('Alpha016','Alpha017')
    i=s.index('            if(result>=0 && host){',s.index('const int result=coreclr_initialize'))
    j=s.index('            return 1;',i)
    return s[:i]+'''            const bool ok=rd17.complete(result,host,domain);
            if(ok)WaylithStartupTrace("CoreCLR: verified coreclr_initialize return PASS");
            else fprintf(waylith,"Initialization incomplete, checkpoint=%u expected domain=%u\\n",rd17.step,rd17.domain);
            output=nullptr;
            alphaEnd(waylith,ok?"CoreCLR initialized; intentional stop before Probe and game":
                "CoreCLR initialization incomplete; no Probe or game");
            // Keep RX and runtime state alive until process teardown. No unverified shutdown callbacks.
            svcExitProcess();
'''+s[j:]
patch(root/'vm/corhost.cpp',cor)
patch(host/'bank.h',bank)
patch(host/'main.cpp',main)
patch(host/'alpha_journal.h',lambda s:once(s,'Boot: Waylith alpha016 timestamp=','Boot: Waylith alpha017 timestamp='))
patch(root/'pal/src/map/libnx/mapping.cpp',lambda s:s.replace('waylith-alpha016-fixtures/','waylith-alpha017-fixtures/'))
subprocess.check_call(['git','-C',str(r),'diff','--check'])
