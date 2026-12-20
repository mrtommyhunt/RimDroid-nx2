# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys,subprocess,shutil,re
here=Path(__file__).resolve().parent
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
def once(s,a,b):
    if s.count(a)!=1:raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def code(s):
    a='    pInfo->setReserveSize(reserveSize);'
    return once(s,a,guard+'''    if (!pInfo->IsDynamicDomain() && !pInfo->IsInterpreted() && !pInfo->IsCollectible() &&
        !pInfo->m_loAddr && !pInfo->m_hiAddr && reserveSize<4u*1024u*1024u)
        reserveSize=4u*1024u*1024u;
#endif
'''+a)
def assembly(s):
    a='INT32 Assembly::ExecuteMainMethod(PTRARRAYREF *stringArgs, BOOL waitForOtherThreads)'
    s=once(s,a,guard+'extern "C" void Rd34Main(unsigned,unsigned,int);\n#endif\n'+a)
    a='            hr = RunMain(pMeth, 1, &iRetVal, stringArgs);'
    return once(s,a,guard+'''            Rd34Main(0,0,0);
            EX_TRY
            {
                hr = RunMain(pMeth, 1, &iRetVal, stringArgs);
            }
            EX_HOOK
            {
                Rd34Main(1,(unsigned)GET_EXCEPTION()->GetHR(),0);
            }
            EX_END_HOOK;
            Rd34Main(2,(unsigned)hr,SUCCEEDED(hr)?iRetVal:0);
#else
'''+a+'\n#endif')
def bank(s):
    a=s.index('extern "C" void* Rd12Reserve(size_t n){')
    b=s.index('extern "C" void Rd12Jump(',a)
    s=s[:a]+'@RESERVE@\n'+s[b:]
    a=s.index('    bool inside=pc>=span.base')
    b=s.index('    WaylithStartupTrace(inside?',a)
    s=s[:a]+'@DISPATCH@\n'+s[b:]
    s=once(s,'static Jit code{};','static Jit jitHeaps[Rd34Pool::limit]{};')
    s=once(s,'static RdWindow span, islands;','static Rd34Pool arena;')
    s=once(s,'static unsigned char jump[16];','')
    s=once(s,'static Handle owner=INVALID_HANDLE;','')
    s=once(s,'static std::atomic<size_t> visibleIslands{0};','')
    s=once(s,'    const size_t off=to-span.base;', '''    auto& code=jitHeaps[arena.selected];
    const size_t off=to-span.base;''')
    s=once(s,'    if(phase.load()==9)rd15Reset();','''    require((phase.load()==9 || phase.load()==3) && arena.select((uintptr_t)p,n),
            "BLOCKED: Alpha034 unknown heap, repeated or uncommitted method");
    if(phase.load()==9)rd15Reset();
    links.pool=islands.base+islands.end;''')
    s=once(s,'(h+methodSize<=span.base || h>=islands.base+islands.capacity)','arena.separate(h,methodSize)')
    s=once(s,'(t<span.base || t>=islands.base+islands.capacity)','(arena.index(t)==Rd34Pool::limit || ledger.entry(t))')
    s=once(s,'visibleIslands.store(', 'arena.current().visible.store(')
    s=once(s,'memcpy(jump,data,16)', 'memcpy(arena.current().jump,data,16)')
    s=once(s,'memcmp(base,jump,16)', 'memcmp(base,arena.current().jump,16)')
    s=s.replace('publish(span,','publish(arena.current().span,').replace('publish(islands,','publish(arena.current().islands,')
    s=re.sub(r'\b(span|islands)\.',r'arena.current().\1.',s)
    s=s.replace('@RESERVE@',(here/'reserve.inc').read_text()).replace('@DISPATCH@',(here/'dispatch.inc').read_text())
    a='    published.store(ledger.count,std::memory_order_release);'
    s=once(s,a,a+r'''
    if(ledger.count==1 || ledger.count%128==0 || arena.current().span.end==methodSize+24){
        const auto& h=arena.current();
        fprintf(output,"Alpha034 heap=%zu/%zu methods=%zu/%zu used=%zu committed=%zu capacity=%zu branches=%zu/%zu\n",
            arena.selected+1,arena.count.load(),ledger.count,size_t(RdLedger::limit),
            h.span.end,h.span.committed,h.span.capacity,h.islands.end/16,h.islands.capacity/16);
        fflush(output);
    }''')
    return s+r'''
extern "C" void Rd34Main(unsigned stage,unsigned hr,int rc){
    char note[180];
    snprintf(note,sizeof note,"Alpha034 RunMain %s hr=0x%08x result=%d",
        stage==0?"entering":stage==1?"exception":"returned",hr,rc);
    WaylithStartupTrace(note);
}
'''
if __name__=='__main__':
    r=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha033/adapt.py'),str(r)])
    core=r/'src/coreclr'
    host=core/'pal/tests/libnx/host'
    maps=core/'pal/src/map/libnx'
    for name in ['heaps.h','branches.h','ledger.h']:shutil.copyfile(here/name,host/name)
    for path,fn in [(core/'vm/codeman.cpp',code),(core/'vm/assembly.cpp',assembly),(host/'bank.h',bank)]:
        path.write_text(fn(path.read_text()))
    for path in [*host.glob('*.h'),*host.glob('*.cpp'),maps/'mapping.cpp']:
        s=path.read_text()
        s=s.replace('waylith-alpha033-fixtures','waylith-alpha034-fixtures').replace('Waylith alpha033','Waylith alpha034').replace('Alpha033 X:','Alpha034 X:')
        if path.name=='main.cpp':s=s.replace('ledger.count,islands.end/16','ledger.count,arena.current().islands.end/16')
        path.write_text(s)
    subprocess.check_call(['git','-C',str(r),'diff','--check'])
