# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha043/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha043','waylith-alpha044').replace('Waylith alpha043','Waylith alpha044').replace('Alpha043 X:','Alpha044 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 043','ALPHA 044')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
jit=core/'vm/jitinterface.cpp'

for dest in [host,core/'vm']:shutil.copyfile(here/'signal44.h',dest/'signal44.h')
a='static TADDR UnsafeJitFunctionWorker('
edit(jit,a,guard+(here/'vm44.inc').read_text()+'\n#endif\n'+a)
edit(jit,'    Rd43SignalScope signal43(methodInfo,ftn);','    Rd44SignalScope signal44(methodInfo,ftn);')
with bank.open('a') as out:
    out.write(r'''
#include "signal44.h"
extern "C" bool Rd44Signal(unsigned stage){
    static std::atomic<Handle> requester{INVALID_HANDLE};
    Handle h=threadGetCurHandle();
    if(!rd22Game || h!=rd12::startup)return false;
    if(stage==0)return requester.load()==h;
    if(stage==1){
        requester.store(h);
        WaylithStartupTrace("Alpha044 exact Waylith signal helper matched");
    }else{
        requester.store(INVALID_HANDLE);
        WaylithStartupTrace(stage==2?"Alpha044 compiling inert disposable POSIX registration":"Alpha044 CoreLib signal signature mismatch");
        if(rd38DisplayOwner.load()==h)rd38Draw(stage==2?"Desktop signal callbacks unavailable":"Signal signature differs");
    }
    return true;
}
extern "C" int32_t Rd44Pid(){
    u64 pid=0;
    Result rc=svcGetProcessId(&pid,CUR_PROCESS_HANDLE);
    int32_t value=rd44::pid(R_SUCCEEDED(rc),pid);
    static std::atomic<bool> reported{false};
    if(!reported.exchange(true)){
        char msg[112];
        snprintf(msg,sizeof msg,"Alpha044 process ID=%d kernel result=0x%x",int(value),unsigned(rc));
        WaylithStartupTrace(msg);
    }
    return value;
}
extern "C" void Rd44Proc(){
    WaylithStartupTrace("Alpha044 Linux coredump_filter unavailable on Kaihen; no SD file created");
}
''')
native=r/'src/native/libs/System.Native'
edit(native/'pal_process_libnx.c','int32_t SystemNative_GetPid(void)\n{\n    return -1;', '''int32_t SystemNative_GetPid(void)
{
    extern int32_t Rd44Pid(void);
    return Rd44Pid();''')
a='    while ((result = open(path, flags, (mode_t)mode)) < 0 && errno == EINTR);'
edit(native/'pal_io.c',a,'''#if defined(TARGET_LIBNX)
    if (path && strcmp(path,"/proc/self/coredump_filter")==0 && (flags & (O_WRONLY|O_RDWR))) {
        extern void Rd44Proc(void);
        Rd44Proc();
        errno=ENOENT;
        return -1;
    }
#endif
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
