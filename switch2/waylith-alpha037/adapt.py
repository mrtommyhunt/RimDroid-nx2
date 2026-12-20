# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha036/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha036','waylith-alpha037').replace('Waylith alpha036','Waylith alpha037').replace('Alpha036 X:','Alpha037 X:'))
shutil.copyfile(here/'folder.h',host/'folder.h')
bank=host/'bank.h'
a='extern "C" const void* Rd33Service('
edit(bank,a,r'''static int32_t rd37Folder(const void* guid,uint32_t flags,uintptr_t token,void** result){
    bool present=rd36::directory("/switch/waylith-alpha030-game");
    int32_t hr=rd36::checked(present,guid,flags,token,result);
    char line[160];
    snprintf(line,sizeof line,"Alpha037 folder result=0x%08x directory=%d flags=0x%x",unsigned(hr),int(present),unsigned(flags));
    WaylithStartupTrace(line);
    return hr;
}
extern "C" void Rd37Throw(unsigned hr,int again){
    char line[160];
    snprintf(line,sizeof line,"Alpha037 managed throw thread=%x hr=0x%08x rethrow=%d",unsigned(threadGetCurHandle()),hr,again);
    WaylithStartupTrace(line);
}
'''+a)
edit(bank,'(const void*)rd36::known','(const void*)rd37Folder')
edit(bank,'Alpha036 folder ABI','Alpha037 folder ABI')
ex=core/'vm/excep.cpp'
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
a='VOID DECLSPEC_NORETURN RaiseTheExceptionInternalOnly(OBJECTREF throwable, BOOL rethrow, BOOL fForStackOverflow)\n{'
edit(ex,a,guard+'extern "C" void Rd37Throw(unsigned,int);\n#endif\n'+a)
a='    STRESS_LOG3(LF_EH, LL_INFO100, "******* MANAGED EXCEPTION THROWN:'
edit(ex,a,guard+'''    if (!fForStackOverflow && throwable != 0 && throwable != CLRException::GetPreallocatedStackOverflowException() &&
        IsException(throwable->GetMethodTable()))
        Rd37Throw((unsigned)((EXCEPTIONREF)throwable)->GetHResult(),(int)rethrow);
#endif
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
