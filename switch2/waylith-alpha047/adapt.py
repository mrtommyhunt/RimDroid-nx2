# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha046/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha046','waylith-alpha047').replace('Waylith alpha046','Waylith alpha047').replace('Alpha046 X:','Alpha047 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 046','ALPHA 047')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
jit=core/'vm/jitinterface.cpp'

shutil.copyfile(here/'console47.h',core/'vm/console47.h')
a='static TADDR UnsafeJitFunctionWorker('
edit(jit,a,guard+(here/'vm47.inc').read_text()+'\n#endif\n'+a)
a='    Rd46Scope signal46(methodInfo,ftn);'
edit(jit,a,a+'\n    Rd47Scope console47(methodInfo,ftn);')
a='extern "C" void Rd35Compile(const char* assembly,const char* method,unsigned token){'
edit(bank,a,r'''static std::atomic<bool> rd47Watch{false};
extern "C" void Rd47Event(unsigned stage){
    const char* labels[]={"Alpha047 console metadata mismatch","Alpha047 skipping two desktop console signals",
        "Alpha047 verified null-safe console removal","Alpha047 additional CoreLib signal path compiling"};
    WaylithStartupTrace(labels[stage]);
    if(stage==1){
        rd47Watch.store(true);
        if(rd38DisplayOwner.load()==threadGetCurHandle())rd38Draw("Preparing console event handlers");
    }
}
'''+a+r'''
    if(rd47Watch.load() && threadGetCurHandle()==rd12::startup &&
       !(assembly && !strcmp(assembly,"System.Console") && token==0x06000050)){
        rd47Watch.store(false);
        char msg47[220];
        snprintf(msg47,sizeof msg47,"Alpha047 next main-thread compilation %.80s::%.80s token=%08x",
                 assembly?assembly:"?",method?method:"?",token);
        WaylithStartupTrace(msg47);
    }''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
