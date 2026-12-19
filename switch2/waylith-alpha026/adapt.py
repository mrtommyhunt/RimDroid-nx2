# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess,sys
here=Path(__file__).resolve().parent

def once(s,a,b):
    if s.count(a)!=1:raise ValueError((a,s.count(a)))
    return s.replace(a,b)

def cor(s):
    decl='extern "C" void Rd18Stage(unsigned);'
    s=once(s,decl,decl+'\nextern "C" void Rd26Exception(unsigned,const char*);')
    load='    Assembly *pAssembly = AssemblySpec::LoadAssembly(pwzAssemblyPath);'
    return once(s,'\n'+load,'''
#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)
    Assembly *pAssembly = nullptr;
    EX_TRY
    {
        pAssembly = AssemblySpec::LoadAssembly(pwzAssemblyPath);
    }
    EX_HOOK
    {
        Exception *rdError = GET_EXCEPTION();
        unsigned rdCode = (unsigned)rdError->GetHR();
        Rd26Exception(rdCode, nullptr);
        SString rdMessage;
        rdError->GetMessage(rdMessage);
        Rd26Exception(rdCode, rdMessage.GetUTF8());
    }
    EX_END_HOOK;
#else
'''+load+'''
#endif''')

def catalog(s):
    anchor='extern "C" bool Rd22Open(FILE* out){'
    s=once(s,anchor,r'''static FILE* rd26Log;
static bool rd26Seen[512];
extern "C" const char* Rd26Paths(FILE* log){
    static char paths[98304];
    int n=snprintf(paths,sizeof paths,"/switch/waylith-alpha022-runtime/System.Private.CoreLib.dll");
    if(n<=0 || size_t(n)>=sizeof paths)return nullptr;
    for(unsigned i=0;i<rd22Count;i++){
        const char* name=rd22Files[i].name;
        if(!strcmp(name,"RimWorld.dll"))continue;
        int more=snprintf(paths+n,sizeof paths-size_t(n),":/switch/waylith-alpha026-game/%s",name);
        if(more<=0 || size_t(more)>=sizeof paths-size_t(n))return nullptr;
        n+=more;
    }
    fprintf(log,"Alpha026 binding paths bytes=%d catalog=%u\n",n,rd22Count);
    fflush(log);
    return paths;
}
'''+anchor+'\n    rd26Log=out;')
    return once(s,'!strcmp(h,rd22Files[i].hash))return int(i);',r'''!strcmp(h,rd22Files[i].hash)){
        if(rd26Log && !rd26Seen[i]){
            rd26Seen[i]=true;
            fprintf(rd26Log,"Alpha026 verified image %s bytes=%zu\n",rd22Files[i].name,n);
            fflush(rd26Log);
        }
        return int(i);
    }''')

def main(s):
    s=once(s,'#include "rd21inspect.h"',r'''#include "rd21inspect.h"
extern "C" const char* Rd26Paths(FILE*);
extern "C" void Rd26Exception(unsigned hr,const char* message){
    char note[640];
    snprintf(note,sizeof note,"Alpha026 LoadAssembly HRESULT=0x%08x %.540s",hr,message?message:"before message lookup");
    WaylithStartupTrace(note);
}''')
    key='const char* values[]={root,"/switch/waylith-alpha022-runtime/System.Private.CoreLib.dll",'
    return once(s,key,'''const char* rd26Paths=Rd26Paths(waylith);
            if(!rd26Paths){output=nullptr;alphaEnd(waylith,"Assembly path overflow");return 1;}
            const char* values[]={root,rd26Paths,''')

def apply(r):
    core=r/'src/coreclr'
    host=core/'pal/tests/libnx/host'
    pal=core/'pal/src/map/libnx'
    for path in [*host.glob('*.h'),*host.glob('*.cpp'),pal/'mapping.cpp',pal/'catalog.h',core/'vm/corhost.cpp']:
        s=path.read_text()
        if path.parent==host or path.parent==pal:
            s=s.replace('waylith-alpha024-game','waylith-alpha026-game').replace('waylith-alpha022-fixtures','waylith-alpha026-fixtures')
            s=s.replace('Waylith alpha025','Waylith alpha026').replace('Alpha025','Alpha026')
        if path.name=='main.cpp':s=main(s)
        if path.name=='catalog.h':s=catalog(s)
        if path.name=='corhost.cpp':s=cor(s)
        if path.name=='bank.h':
            # A dependency can need compilation while the entry assembly is still binding.
            # Keep entry identity, catalog, hash, permissions and row checks.
            s=once(s,'!rd18.started || !rd18.module || !module || !Rd22Authorize','!rd18.started || !module || !Rd22Authorize')
        if s!=path.read_text():path.write_text(s)

if __name__=='__main__':
    runtime=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha025/adapt.py'),str(runtime)])
    apply(runtime)
    subprocess.check_call(['git','-C',str(runtime),'diff','--check'])
