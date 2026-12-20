# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha053/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha053','waylith-alpha054').replace('Waylith alpha053','Waylith alpha054').replace('Alpha053 X:','Alpha054 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 053','ALPHA 054')

from emit54 import declarations
vm=core/'vm'
shutil.copyfile(here/'select54.h',vm/'select54.h')
file=vm/'comdelegate.cpp'
a='#include "rd20select.h"'
edit(file,a,a+'\n#include "select54.h"\nextern "C" void Rd54Trace(unsigned,unsigned,unsigned,unsigned,unsigned);\n'+declarations())
a='(PCODE)Rd20Shuffle7};'
edit(file,a,'(PCODE)Rd20Shuffle7,'+','.join('(PCODE)Rd54Shuffle'+str(n) for n in range(8,33))+'};')
a='        Rd20Check(n,n>=0 && n<8 ? choices[n] : 0);\n        if(n<0 || n>=8) abort();'
edit(file,a,'''        unsigned count54=(unsigned)rShuffleEntryArray.GetCount();
        if(n<0 && !pDelMT->GetLoaderAllocator()->IsCollectible() && !isInstRetBuff && count54)
            n=rd54Moves(&rShuffleEntryArray[0],count54,DelegateObject::GetOffsetOfMethodPtrAux());
        if(n<0){
            for(unsigned i=0;i<count54 && i<40;i++)
                Rd54Trace(count54,i,rShuffleEntryArray[i].srcofs,rShuffleEntryArray[i].dstofs,
                          unsigned(isInstRetBuff) | (unsigned(pDelMT->GetLoaderAllocator()->IsCollectible())<<1));
        }
        Rd20Check(n,n>=0 && n<=32 ? choices[n] : 0);
        if(n<0 || n>32) abort();''')
edit(bank,'n>=0 && n<8 && entry && !(entry&3) && rd12::perm(entry,12+4*n,Perm_Rx)',
     'n>=0 && n<=32 && entry && !(entry&3) && rd12::perm(entry,n<=7 ? 12+4*n : 44+8*(n-8),Perm_Rx)')
a='    WaylithStartupTrace("Delegate static ARM64 shuffle selected");'
edit(bank,a,'    if(n>=8)WaylithStartupTrace("Alpha054 verified stack delegate RX");\n'+a)
with bank.open('a') as out:
    out.write('''
extern "C" void Rd54Trace(unsigned count,unsigned index,unsigned src,unsigned dst,unsigned flags){
    char line[160];
    snprintf(line,sizeof line,"Alpha054 delegate count=%u index=%u src=%04x dst=%04x flags=%u",count,index,src,dst,flags);
    WaylithStartupTrace(line);
}
''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
