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
def after(s,a,b):
    return once(s,a,a+'\n'+guard+b+'\n#endif')
def threads(s):
    s=before(s,'static ULONG WINAPI KickOffThread(void* pass)','''extern "C" void* Rd32Enter();
extern "C" void Rd32Leave(void*);
struct Rd32Scope {
    void* token;
    Rd32Scope():token(Rd32Enter()){}
    ~Rd32Scope(){Rd32Leave(token);}
};''')
    a='        ManagedThreadBase::KickOff(KickOffThread_Worker, NULL);'
    s=before(s,a,'''        {
        if(GetThread()!=pThread)abort();
        Rd32Scope workerScope;''')
    return after(s,'        PulseAllHelper(pThread);','        }')
def gc(s):
    s=before(s,'void GCToEEInterface::SuspendEE(SUSPEND_REASON reason)','extern "C" void Rd32GC(unsigned);')
    a='    ThreadSuspend::SuspendEE((ThreadSuspend::SUSPEND_REASON)reason);'
    s=before(s,a,'    Rd32GC(0);')
    s=after(s,a,'    Rd32GC(1);')
    return after(s,'    ThreadSuspend::RestartEE(bFinishedGC, TRUE);','    Rd32GC(2);')
def jit(s):
    # Acquire outside the code heap lock. Stop rather than reuse a failed transaction.
    s=after(s,'#include "common.h"','''extern "C" void Rd32Acquire(bool);
extern "C" void Rd32Release(bool);''')
    a='    m_jitManager->AllocCode<CodeHeader>(m_pMethodBeingCompiled,'
    s=before(s,a,'    Rd32Acquire(false);')
    return after(s,'            jitInfo.PublishFinalCodeAddress(ret);','            Rd32Release(false);')
def stub(s):
    a='struct Rd31Reservation {'
    s=once(s,a,'''extern "C" void Rd32Acquire(bool);
extern "C" void Rd32Release(bool);
struct Rd32StubLease {
    Rd32StubLease(){Rd32Acquire(true);}
    ~Rd32StubLease(){Rd32Release(true);}
};
'''+a)
    return once(s,'    Rd31Kind(stubType);','    Rd31Kind(stubType);\n    Rd32StubLease rd32Lease;')
def bank(s):
    src=(here/'worker.inc').read_text()
    i=src.index('extern "C" void Rd32GC')
    a='static bool mine(){'
    s=once(s,'#include "ledger.h"','#include "ledger.h"\n#include "workers.h"\n#include "libnx_threads.h"')
    s=once(s,a,'''static Rd32Workers workers;
static Rd32Writer writer,stubWriter;
static std::atomic<size_t> visibleIslands{0};
static bool participant(){
    Handle h=threadGetCurHandle();
    return (startup==h || workers.has(h)) && (unsigned)svcGetCurrentProcessorNumber()==pinned;
}
'''+a)
    s=once(s,'>=2 && owner==threadGetCurHandle();','>=2 && participant();')
    s=once(s,'static bool active=false;', 'static std::atomic<bool> active{false};')
    s=once(s,'startup==threadGetCurHandle() &&\n        (unsigned)svcGetCurrentProcessorNumber()==pinned,"BLOCKED: foreign managed transition or affinity change"', 'participant(),"BLOCKED: Alpha032 unregistered managed transition or affinity change"')
    s=once(s,'    if(phase.load()==9)rd15Reset();','''    require(writer.mine(threadGetCurHandle()),"BLOCKED: Alpha032 JIT allocation without writer");
    if(phase.load()==9)rd15Reset();''')
    s=once(s,'extern "C" void Rd15Arm(){',src[:i]+'\nextern "C" void Rd15Arm(){')
    s=once(s,'    published.store(ledger.count,std::memory_order_release);',r'''    require(writer.mine(threadGetCurHandle()),"BLOCKED: Alpha032 JIT publication owner");
    visibleIslands.store(islands.end,std::memory_order_release);
    published.store(ledger.count,std::memory_order_release);
    if(workers.count() && (threadGetCurHandle()!=startup || !(ledger.count%32))){
        fprintf(output,"Alpha032 published thread=%x methods=%zu live=%u GC requests=%u suspended=%u restarted=%u\n",
            unsigned(threadGetCurHandle()),ledger.count,workers.count(),rd32Suspend.load(),rd32Paused.load(),rd32Restart.load());
        fflush(output);
    }''')
    s=once(s,'    require(mine() && phase.load()==9 && count==ledger.count,"BLOCKED: incomplete publication");','''    require(mine() && count<=RdLedger::limit,"BLOCKED: Alpha032 publication bounds");''')
    s=once(s,'    require(!inside || ledger.entry(pc),"BLOCKED: unregistered code heap target");','''    bool known=false;
    for(size_t i=0;i<count && inside;i++)if(ledger.entries[i].pc==pc){known=true;break;}
    require(!inside || known,"BLOCKED: unregistered code heap target");''')
    s=once(s,'    if(islands.end)armICacheInvalidate((void*)islands.base,islands.end);','''    const size_t used=visibleIslands.load(std::memory_order_acquire);
    if(used)armICacheInvalidate((void*)islands.base,used);''')
    a='WaylithStartupTrace("RimWorld.dll loaded with verified read-only snapshot");'
    s=once(s,a,'{rd12::Rd32Lock lock(&rd12::rd32TableLock);rd12::accepting=true;}\n        '+a)
    s=once(s,'static bool rd22Game=false,rd22Main=false;','static bool rd22Game=false;\nstatic std::atomic<bool> rd22Main{false};')
    for a in ['    rd12::require(rd30.count<','    rd12::require(rd12::mine() && rd22Game && rd18.started && rd18.module && valid &&']:
        s=once(s,a,'    rd12::Rd32Lock guard32(&rd12::rd32RootLock);\n'+a)
    s=once(s,'    rd12::require(Rd30CanRoot() && rd30.add(method,module,root),','''    rd12::require(Rd30CanRoot(),"BLOCKED: Alpha032 dynamic registration window");
    rd12::Rd32Lock guard32(&rd12::rd32RootLock);
    rd12::require(rd30.add(method,module,root),''')
    return s+'\n'+src[i:]
def main(s):
    return once(s,'                active=false;','                rd12::rd32Close();\n                active=false;')
if __name__=='__main__':
    r=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha031/adapt.py'),str(r)])
    core=r/'src/coreclr'
    vm=core/'vm'
    host=core/'pal/tests/libnx/host'
    maps=core/'pal/src/map/libnx'
    shutil.copyfile(here/'workers.h',host/'workers.h')
    for path,fn in [(vm/'comsynchronizable.cpp',threads),(vm/'gcenv.ee.cpp',gc),(vm/'jitinterface.cpp',jit),(vm/'stublink.cpp',stub),(host/'bank.h',bank),(host/'main.cpp',main)]:
        path.write_text(fn(path.read_text()))
    p=maps/'catalog.h'
    s=once(p.read_text(),'if(rd26Log && !rd26Seen[i]){\n            rd26Seen[i]=true;', 'if(rd26Log && !__atomic_exchange_n(&rd26Seen[i],true,__ATOMIC_RELAXED)){')
    p.write_text(s)
    for path in [*host.glob('*.h'),*host.glob('*.cpp'),maps/'mapping.cpp']:
        s=path.read_text()
        path.write_text(s.replace('waylith-alpha031-fixtures','waylith-alpha032-fixtures').replace('Waylith alpha031','Waylith alpha032').replace('Alpha031 X:','Alpha032 X:'))
    subprocess.check_call(['git','-C',str(r),'diff','--check'])
