# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha058/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha058','waylith-alpha062').replace('Waylith alpha058','Waylith alpha062').replace('Alpha058 X:','Alpha062 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 058','ALPHA 062')

shutil.copyfile(here/'font59.h',host/'font59.h')
edit(bank,'#include "interop.h"','#include "interop.h"\n#include "font59.h"')
a='    bool allowed=env49 || free40 || (!shared && rd33::allowed(image,lib,name)) ||'
edit(bank,a,r'''    const bool font59=rd59::allow(image,target36,shared!=nullptr,token,lib,name,sig40,len40);
    if(rd59::eq(lib,"imgui_freetype") || rd59::eq(lib,"imgui")){
        fprintf(output,"Alpha062 UI stub %s/%s token=%08x allowed=%d signature=",lib,name?name:"?",token,int(font59));
        for(unsigned j=0;sig40 && j<len40 && j<40;j++)fprintf(output,"%02x",unsigned(sig40[j]));
        fprintf(output," owner=%s stub=%s shared=%d bytes=%u\n",image?image:"?",target36?target36:"?",int(shared!=nullptr),unsigned(len40));fflush(output);
    }
    bool allowed=font59 || env49 || free40 || (!shared && rd33::allowed(image,lib,name)) ||''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])

# Log the VM call boundary, not a speculative successful JIT return.
mt=core/'vm/methodtable.cpp'
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
def gated(s):
    return '\n'+guard+s+'\n#endif\n'
a='#include "common.h"'
edit(mt,a,a+gated('extern "C" void Rd62Ctor(unsigned,const char*);'))
src=mt.read_text()
start=src.index('BOOL MethodTable::RunClassInitEx(')
end=src.index('\n}',start)
part=src[start:end]
def insert(marker,code):
    global part
    assert part.count(marker)==1,marker
    part=part.replace(marker,gated(code)+marker)
insert('    BOOL fRet = FALSE;', '''    auto* pe62=GetModule()->GetPEAssembly();
    const char* name62=pe62 ? pe62->GetSimpleName() : nullptr;
    const unsigned id62=(name62 && !strcmp(name62,"UnityStubs")) ? GetCl() : 0;''')
insert('        if (pCanonMT->IsSharedByGenericInstantiations())','    if(id62) Rd62Ctor(id62,"before call");')
insert('        fRet = TRUE;','    if(id62) Rd62Ctor(id62,"returned");')
insert('        // Exception set by parent','    if(id62) Rd62Ctor(id62,"exception");')
mt.write_text(src[:start]+part+src[end:])
a='extern "C" void Rd35Compile(const char* assembly,const char* method,unsigned token){'
edit(bank,a,r'''extern "C" void Rd62Ctor(unsigned id,const char* phase){
    char line[144];
    snprintf(line,sizeof line,"Alpha062 UnityStubs TypeDef=%08x thread=%x .cctor %s",id,unsigned(threadGetCurHandle()),phase);
    WaylithStartupTrace(line);
}
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
