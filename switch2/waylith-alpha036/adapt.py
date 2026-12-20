# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha035/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha035','waylith-alpha036').replace('Waylith alpha035','Waylith alpha036').replace('Alpha035 X:','Alpha036 X:'))
shutil.copyfile(here/'folder.h',host/'folder.h')
jit=core/'vm/jitinterface.cpp'
bank=host/'bank.h'
edit(jit,'bool Rd33Begin(const void*,const void*,','bool Rd33Begin(const void*,const void*,const void*,size_t,')
edit(jit,'stub->GetModule()!=mod || mod->IsSystem()','mod->IsSystem() || stub->GetModule()->IsSystem() || stub->GetLoaderAllocator()->IsCollectible()')
edit(jit,'    return layout && !layout->IsMapped() && Rd33Begin(stub,mod,layout->GetBase(),layout->GetSize(),','''    auto* target36=stub->GetModule();
    auto* pe36=target36->GetPEAssembly();
    auto* other36=pe36 ? pe36->GetLoadedLayout() : nullptr;
    if(!other36 || other36->IsMapped())return false;
    return layout && !layout->IsMapped() && Rd33Begin(stub,target36,
        target36==mod ? nullptr : other36->GetBase(),other36->GetSize(),layout->GetBase(),layout->GetSize(),''')
edit(bank,'#include "interop.h"','#include "interop.h"\n#include "folder.h"')
edit(bank,'bool Rd33Begin(const void* stub,const void* mod,','bool Rd33Begin(const void* stub,const void* mod,const void* shared,size_t sharedSize,')
edit(bank,'    bool allowed=rd33::allowed(image,lib,name);',r'''    const char* target36=shared?Rd33Image(shared,sharedSize,0x06000001):image;
    bool folder36=rd36::folder(image,lib,name);
    bool allowed=(!shared && rd33::allowed(image,lib,name)) ||
        (folder36 && (!shared || rd33::eq(target36,"com.rlabrecque.steamworks.net.dll")));
    fprintf(output,"Alpha036 owner=%s stub=%s shared=%d\n",image?image:"?",target36?target36:"?",int(shared!=nullptr));''')
edit(bank,' || !rd33::steam(lib))return nullptr;', ' || (!rd33::steam(lib) && !rd33::eq(name,"SHGetKnownFolderPath")))return nullptr;')
edit(bank,'    if(!rd33::allowed(image,lib,name))return nullptr;',r'''    if(rd36::folder(image,lib,name)){
        bool ok36=rd36::signature(sig,len);
        fprintf(output,"Alpha036 folder ABI accepted=%d signature=",int(ok36));
        for(unsigned i=0;sig && i<len && i<32;i++)fprintf(output,"%02x",unsigned(sig[i]));
        fprintf(output,"\n");fflush(output);
        return ok36 ? (const void*)rd36::known : nullptr;
    }
    if(!rd33::steam(lib) || !rd33::allowed(image,lib,name))return nullptr;''')
edit(jit,'        if(!rd18Allowed) abort();','''        if(!rd18Allowed){
            Rd35Compile("Alpha036 rejected",m_pMethodBeingCompiled->IsILStub()?"IL stub":"method",m_pMethodBeingCompiled->GetMemberDef());
            abort();
        }''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
