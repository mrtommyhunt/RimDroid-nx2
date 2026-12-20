# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha040/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha040','waylith-alpha041').replace('Waylith alpha040','Waylith alpha041').replace('Alpha040 X:','Alpha041 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 040','ALPHA 041')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
ex=core/'vm/excep.cpp'
a='extern "C" void Rd37Throw(unsigned,int);'
edit(ex,a,a+'''
extern "C" void Rd41Exception(unsigned,unsigned,const char*,const char*,const char*);''')
a='        Rd37Throw((unsigned)((EXCEPTIONREF)throwable)->GetHResult(),(int)rethrow);'
edit(ex,a,'''    {
'''+a+'''
        OBJECTREF item41=throwable;
        for(unsigned depth41=0;depth41<4 && item41!=NULL;depth41++){
            MethodTable* mt41=item41->GetMethodTable();
            if(!IsException(mt41))break;
            EXCEPTIONREF ex41=(EXCEPTIONREF)item41;
            STRINGREF msg41=ex41->GetMessage();
            char text41[241];
            unsigned size41=msg41==NULL?0:msg41->GetStringLength();
            if(size41>240)size41=240;
            for(unsigned i41=0;i41<size41;i41++){
                unsigned ch41=msg41->GetBuffer()[i41];
                text41[i41]=(ch41>=32 && ch41<127)?(char)ch41:' ';
            }
            text41[size41]=0;
            LPCUTF8 ns41=nullptr;
            LPCUTF8 type41=mt41->GetFullyQualifiedNameInfo(&ns41);
            Rd41Exception(depth41,(unsigned)ex41->GetHResult(),ns41,type41,text41);
            OBJECTREF next41=ex41->GetInnerException();
            if(next41==item41)break;
            item41=next41;
        }
    }''')
jit=core/'vm/jitinterface.cpp'
a='void CEEInfo::getCallInfo('
edit(jit,a,guard+'''extern "C" void Rd41Reference(const char*,const char*,const char*,const char*);
#endif
'''+a)
a='    // Spec says that a callvirt lookup ignores static methods. Since static methods'
edit(jit,a,guard+'''    if(callerHandle && pMD){
        MethodDesc* source41=GetMethod(callerHandle);
        if(source41 && !source41->IsDynamicMethod() && source41->GetMemberDef()==0x06000010){
            auto* pe41=source41->GetModule()->GetPEAssembly();
            if(pe41 && pe41->GetSimpleName() && !strcmp(pe41->GetSimpleName(),"Brutal.Core.Common")){
                LPCUTF8 ns41=nullptr;
                LPCUTF8 owner41=source41->GetMethodTable()->GetFullyQualifiedNameInfo(&ns41);
                LPCUTF8 targetNS41=nullptr;
                LPCUTF8 target41=pMD->GetMethodTable()->GetFullyQualifiedNameInfo(&targetNS41);
                Rd41Reference(owner41,targetNS41,target41,pMD->GetName());
            }
        }
    }
#endif
'''+a)
a='    rd38Progress(assembly,method);'
edit(bank,a,a+'''
    if(assembly && !strcmp(assembly,"Brutal.Core.Common") && token==0x06000010){
        WaylithStartupTrace("Alpha041 compiling Brutal.Core.Common initializer 06000010");
        if(rd38DisplayOwner.load()==threadGetCurHandle())rd38Draw("Preparing engine platform settings");
    }''')
with bank.open('a') as out:
    out.write((here/'trace.inc').read_text())
subprocess.check_call(['git','-C',str(r),'diff','--check'])
