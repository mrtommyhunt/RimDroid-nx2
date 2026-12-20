# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha048/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha048','waylith-alpha049').replace('Waylith alpha048','Waylith alpha049').replace('Alpha048 X:','Alpha049 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 048','ALPHA 049')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
jit=core/'vm/jitinterface.cpp'


shutil.copyfile(here/'env49.h',host/'env49.h')
a='#include "interop.h"'
edit(bank,a,a+r'''
#include "env49.h"
static int rd49Setenv(const char* key,const char* value,int overwrite){
    const int prior=errno;
    int rc=rd49::apply(key,value,overwrite);
    int error=rc?errno:0;
    char msg[200];
    snprintf(msg,sizeof msg,"Alpha049 setenv key=%.96s overwrite=%d result=%d errno=%d",
        key?key:"?",int(overwrite!=0),rc,error);
    WaylithStartupTrace(msg);
    errno=rc?error:prior;
    return rc;
}
static void rd49SetenvVoid(const char* key,const char* value,int overwrite){
    (void)rd49Setenv(key,value,overwrite);
}
''')
a='    bool allowed=free40 || (!shared && rd33::allowed(image,lib,name)) ||'
edit(bank,a,r'''    bool env49=rd49::allow(image,target36,shared!=nullptr,token,lib,name,sig40,len40);
    if(rd49::eq(name,"setenv")){
        fprintf(output,"Alpha049 setenv eligible=%d signature=",int(env49));
        for(unsigned i=0;sig40 && i<len40 && i<32;++i)fprintf(output,"%02x",unsigned(sig40[i]));
        fprintf(output,"\n");fflush(output);
    }
    bool allowed=env49 || free40 || (!shared && rd33::allowed(image,lib,name)) ||''')
a='(!rd33::steam(lib) && !rd33::eq(name,"SHGetKnownFolderPath"))'
edit(bank,a,'(!rd33::steam(lib) && !rd33::eq(name,"SHGetKnownFolderPath") && !rd49::eq(name,"setenv"))')
a='    if(rd36::folder(image,lib,name)){'
edit(bank,a,'''    if(rd49::owner(image,token,lib,name) && rd49::signature(sig,len)){
        WaylithStartupTrace("Alpha049 binding verified Waylith libc/setenv");
        return sig[2]==1?(const void*)rd49SetenvVoid:(const void*)rd49Setenv;
    }
'''+a)
io=r/'src/native/libs/System.Native/pal_io.c'
a='if (result<0 || (flags & (O_WRONLY|O_RDWR|O_CREAT)))'
edit(io,a,'if (result<0 || (flags & (O_WRONLY|O_RDWR|O_CREAT)) || (path && strstr(path,"Vulkan")))')
a='    rd38Progress(assembly,method);'
edit(bank,a,'''    if(assembly && method && !strcmp(assembly,"Waylith") &&
        (!strcmp(method,"ReadStage") || !strcmp(method,"ResolveStage") || !strcmp(method,"CreateInstance"))){
        char note[144];
        snprintf(note,sizeof note,"Alpha049 Vulkan startup compiling %.80s",method);
        WaylithStartupTrace(note);
    }
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
