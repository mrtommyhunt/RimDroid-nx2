# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha044/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha044','waylith-alpha045').replace('Waylith alpha044','Waylith alpha045').replace('Alpha044 X:','Alpha045 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 044','ALPHA 045')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
jit=core/'vm/jitinterface.cpp'

shutil.copyfile(here/'signal45.h',core/'vm/signal45.h')
edit(jit,(here.parent/'waylith-alpha044/vm44.inc').read_text().strip(),(here/'vm45.inc').read_text().strip())
a='extern "C" bool Rd44Signal(unsigned stage){'
edit(bank,a,r'''static bool rd45Alternate=false;
static std::atomic<unsigned> rd45Phase{0};
extern "C" bool Rd45Alternate(){return rd45Alternate;}
extern "C" unsigned Rd45Phase(){return rd45Phase.load();}
extern "C" void Rd45Allocation(unsigned step){
    if(rd45Phase.load()!=2 || threadGetCurHandle()!=rd12::startup)return;
    WaylithStartupTrace(step==1?"Alpha045 finalizable allocation begin":"Alpha045 finalizable allocation returned");
}
'''+a)
a='        requester.store(INVALID_HANDLE);'
edit(bank,a,a+'''
        if(stage==2){
            WaylithStartupTrace(rd45Alternate?"Alpha045 parameterless constructor selected":"Alpha045 token constructor selected");
            rd45Phase.store(1);
        }''')
a='extern "C" int32_t Rd44Pid(){'
edit(bank,a,a+'''
    unsigned phase45=rd45Phase.load();
    if(phase45 && threadGetCurHandle()==rd12::startup){
        if(phase45==1){
            rd45Phase.store(2);
            WaylithStartupTrace("Alpha045 registration before newobj");
        }else if(phase45==2){
            rd45Phase.store(3);
            WaylithStartupTrace("Alpha045 registration after newobj");
        }
    }''')
main=host/'main.cpp'
a='            if(ready22 && (down&HidNpadButton_X)){'
edit(main,a,a+'''
                rd45Alternate=(padGetButtons(&pad)&HidNpadButton_R)!=0;''')
a='        PadState pad;padConfigureInput'
edit(main,a,'''        puts("X: token constructor    Hold R + X: parameterless comparison");
'''+a)
gc=core/'vm/gchelpers.cpp'
a='OBJECTREF AllocateObject(MethodTable *pMT'
edit(gc,a,guard+'extern "C" void Rd45Allocation(unsigned);\n#endif\n'+a)
a='        Object* orObject = (Object*)Alloc(totalSize, flags);'
edit(gc,a,guard+'''        if(flags & GC_ALLOC_FINALIZE)Rd45Allocation(1);
#endif
'''+a)
a='        PublishObjectAndNotify(orObject, flags);\n        oref = OBJECTREF_TO_UNCHECKED_OBJECTREF(orObject);'
edit(gc,a,a+'\n'+guard+'''        if(flags & GC_ALLOC_FINALIZE)Rd45Allocation(2);
#endif''')
trace=host/'trace.cpp'
a='extern "C" void __wrap_PAL_LibnxBeginException(LibnxExceptionState* state)'
edit(trace,a,'extern "C" unsigned Rd45Phase();\n'+a)
a='    for (unsigned i = 0; i < 29; ++i) {'
edit(trace,a,'''    snprintf(text,sizeof(text),"Alpha045 native fault registration phase=%u",Rd45Phase());
    LibnxRuntimeDiagnostic(text);
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
