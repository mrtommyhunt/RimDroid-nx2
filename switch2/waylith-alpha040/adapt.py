# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha039/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha039','waylith-alpha040').replace('Waylith alpha039','Waylith alpha040').replace('Alpha039 X:','Alpha040 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 039','ALPHA 040')
shutil.copyfile(here/'cleanup.h',host/'cleanup.h')
jit=core/'vm/jitinterface.cpp'
a='bool Rd33Begin(const void*,const void*,const void*,size_t,const void*,size_t,unsigned,const char*,const char*);'
edit(jit,a,a[:-2]+',const uint8_t*,unsigned);')
a='    return layout && !layout->IsMapped() && Rd33Begin(stub,target36,'
edit(jit,a,'''    PCCOR_SIGNATURE sig40=nullptr;
    DWORD len40=0;
    owner->GetSig(&sig40,&len40);
'''+a)
a='        owner->GetMemberDef(),owner->GetLibNameRaw(),owner->GetEntrypointName());'
edit(jit,a,a[:-2]+',sig40,len40);')
edit(bank,'#include "interop.h"','#include "interop.h"\n#include "cleanup.h"')
a=next(l for l in bank.read_text().splitlines() if l.startswith('extern "C" bool Rd33Begin('))
assert a.endswith('){')
edit(bank,a,a[:-2]+',const uint8_t* sig40,unsigned len40){')
a='    bool allowed=(!shared && rd33::allowed(image,lib,name)) ||'
edit(bank,a,r'''    const bool free40=rd40::cleanup(image,target36,shared!=nullptr,token,lib,name,sig40,len40);
    if(rd33::eq(lib,"stb")){
        fprintf(output,"Alpha040 STB cleanup accepted=%d token=%08x signature=",int(free40),token);
        for(unsigned i=0;sig40 && i<len40 && i<32;i++)fprintf(output,"%02x",unsigned(sig40[i]));
        fprintf(output,"\n");fflush(output);
    }
    bool allowed=free40 || (!shared && rd33::allowed(image,lib,name)) ||''')
with bank.open('a') as out:
    out.write('''
extern "C" void Rd40Released(){
    if(rd38DisplayOwner.load()==threadGetCurHandle())rd38Draw("Image memory released");
}
''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
