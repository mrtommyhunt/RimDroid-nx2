#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys,subprocess,shutil
here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha019/adapt.py'),str(r)])
root=r/'src/coreclr'
host=root/'pal/tests/libnx/host'
def once(s,a,b):
    if s.count(a)!=1:raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def version(s):return s.replace('alpha019','alpha020').replace('Alpha019','Alpha020')
def patch(p,fn):p.write_text(fn(p.read_text()))
def delegate(s):
    gate='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
    pre=gate+'#include "rd20select.h"\nextern "C" void Rd20Check(int,uintptr_t);\n'
    for n in range(8):
        name=f'Rd20Shuffle{n}'
        lines=['.pushsection .text.rd20,"ax",%progbits','.p2align 2','.global '+name,'.type '+name+',%function',name+':','ldr x16,[x0,#32]','add x11,x0,#32']
        lines += [f'mov x{i},x{i+1}' for i in range(n)]
        lines += ['br x16','.size '+name+',.-'+name,'.popsection']
        pre+='extern "C" void '+name+'();\n__asm__(R"rd20(\n'+'\n'.join(lines)+'\n)rd20");\n'
    a='static PCODE SetupShuffleThunk(MethodTable * pDelMT, MethodDesc *pTargetMeth)'
    s=once(s,a,pre+'#endif\n'+a)
    start=s.index('        ShuffleThunkCache* pShuffleThunkCache = s_pShuffleThunkCache;',s.index(a))
    end=s.index('\n    }',start)
    body='''        static const PCODE choices[] = {'''+','.join('(PCODE)Rd20Shuffle'+str(i) for i in range(8))+'''};
        int n=-1;
        if (!pDelMT->GetLoaderAllocator()->IsCollectible() && !isInstRetBuff &&
            rShuffleEntryArray.GetCount()>0 && rShuffleEntryArray.GetCount()<=8)
            n=rd20Moves(&rShuffleEntryArray[0],(unsigned)rShuffleEntryArray.GetCount(),DelegateObject::GetOffsetOfMethodPtrAux());
        Rd20Check(n,n>=0 && n<8 ? choices[n] : 0);
        if(n<0 || n>=8) abort();
        pShuffleThunk=Stub::NewStub(choices[n],NEWSTUB_FL_SHUFFLE_THUNK);
'''
    return s[:start]+gate+body+'#else\n'+s[start:end]+'\n#endif'+s[end:]
shutil.copyfile(here/'select.h',root/'vm/rd20select.h')
patch(root/'vm/comdelegate.cpp',delegate)
patch(host/'bank.h',lambda s:version(s)+'''
extern "C" void Rd20Check(int n,uintptr_t entry){
    Rd15Gate();
    rd12::require(n>=0 && n<8 && entry && !(entry&3) && rd12::perm(entry,12+4*n,Perm_Rx),
                  "BLOCKED: unsupported delegate shuffle layout or RX permissions");
    fprintf(output,"Delegate static shuffle moves=%d entry=%p\\n",n,(void*)entry);
    WaylithStartupTrace("Delegate static ARM64 shuffle selected");
}
''')
for path in (host/'main.cpp',host/'alpha_journal.h',root/'pal/src/map/libnx/mapping.cpp'):patch(path,version)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
