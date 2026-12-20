# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha037/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha037','waylith-alpha038').replace('Waylith alpha037','Waylith alpha038').replace('Alpha037 X:','Alpha038 X:'))
bank=host/'bank.h'
main=host/'main.cpp'
vm=core/'vm/finalizerthread.cpp'
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
a='void FinalizerThread::FinalizeAllObjects()'
edit(vm,a,guard+'''extern "C" void* Rd38FinalizerEnter();
extern "C" void Rd38FinalizerLeave(void*);
struct Rd38Scope {
    void* registration;
    Rd38Scope():registration(Rd38FinalizerEnter()){}
    ~Rd38Scope(){if(registration)Rd38FinalizerLeave(registration);}
};
#endif
'''+a)
a='    FireEtwGCFinalizersBegin_V1(GetClrInstanceId());'
edit(vm,a,guard+'''    if(GetThread()!=GetFinalizerThread()) abort();
    Rd38Scope finalizerScope;
#endif
'''+a)
with bank.open('a') as out:
    out.write((here/'finalizer.inc').read_text())
a='extern "C" void Rd35Compile(const char* assembly,const char* method,unsigned token){'
anchor='static int32_t rd37Folder('
edit(bank,anchor,(here/'status.inc').read_text()+'\n'+anchor)
edit(bank,a,a+'\n    rd38Progress(assembly,method);')
edit(main,'        consoleExit(nullptr);','''        Rd38ConsoleLifetime display38;
        if(rd22Game && attempt){
            rd38DisplayOwner=threadGetCurHandle();
            rd38Draw("Starting CoreCLR");
        }else consoleExit(nullptr);''')
a='    WaylithStartupTrace(line);\n    return hr;'
edit(bank,a,'''    if(hr==0 && rd38DisplayOwner==threadGetCurHandle())rd38Draw("SD folder verified");
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
