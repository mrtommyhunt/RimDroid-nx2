# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha051/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha051','waylith-alpha052').replace('Waylith alpha051','Waylith alpha052').replace('Alpha051 X:','Alpha052 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 051','ALPHA 052')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
ex=core/'vm/excep.cpp'
a='            ExceptionNotifications::DeliverNotification(FirstChanceExceptionHandler, &oThrowable);'
s=ex.read_text()
body=s[s.index('        OBJECTREF item41=throwable;'):s.index('            item41=next41;')+len('            item41=next41;')]
body=body.replace('item41=throwable','item41=oThrowable').replace('Rd41Exception(','Rd52Chance(')
edit(ex,a,guard+'            {\n'+body+'\n        }\n            }\n#endif\n'+a)
a='void ExceptionNotifications::DeliverFirstChanceNotification()'
edit(ex,a,guard+'extern "C" void Rd52Chance(unsigned,unsigned,const char*,const char*,const char*);\n#endif\n'+a)
a='extern "C" void Rd41Exception(unsigned depth,'
edit(bank,a,'static std::atomic<bool> rd52Missing{false};\n'+a)
a='    if(msg && strstr(msg,"WaylithClr.SelfProfiler"))'
edit(bank,a,'    if(msg && strstr(msg,"WaylithClr.SelfProfiler"))rd52Missing.store(true);\n'+a)
with bank.open('a') as out:
    out.write(r'''
extern "C" bool Rd52Missing(){return rd52Missing.load();}
extern "C" void Rd52Method(unsigned tok,const char* ns,const char* cls,const char* name,unsigned size,unsigned action){
    char line[360];
    snprintf(line,sizeof line,"Alpha052 method %08x %.80s.%.80s::%.80s bytes=%u action=%u",tok,ns?ns:"",cls?cls:"?",name?name:"?",size,action);
    WaylithStartupTrace(line);
}
extern "C" void Rd52Chance(unsigned depth,unsigned hr,const char* ns,const char* type,const char* msg){
    static std::atomic<unsigned> count{0};
    if(count.fetch_add(1)>=128)return;
    char line[560];
    snprintf(line,sizeof line,"Alpha052 first chance thread=%x depth=%u hr=%08x %.60s.%.80s message=%.240s",unsigned(threadGetCurHandle()),depth,hr,ns?ns:"",type?type:"?",msg?msg:"");
    WaylithStartupTrace(line);
}
''')
jit=core/'vm/jitinterface.cpp'
shutil.copyfile(here/'policy52.h',core/'vm/policy52.h')
a='static TADDR UnsafeJitFunctionWorker('
edit(jit,a,guard+(here/'vm52.inc').read_text()+'\n#endif\n'+a)
a='    Rd48Scope audio48(methodInfo,ftn);'
edit(jit,a,a+'\n    Rd52Scope scope52(methodInfo,ftn);')
a='source41->GetMemberDef()==0x06000010'
edit(jit,a,'('+a+' || source41->GetMemberDef()==0x06002230 || source41->GetMemberDef()==0x0600225c)')
a='!strcmp(pe41->GetSimpleName(),"Brutal.Core.Common")'
edit(jit,a,'('+a+' || !strcmp(pe41->GetSimpleName(),"Waylith"))')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
