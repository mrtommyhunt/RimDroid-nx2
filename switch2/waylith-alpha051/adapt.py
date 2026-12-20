# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha050/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha050','waylith-alpha051').replace('Waylith alpha050','Waylith alpha051').replace('Alpha050 X:','Alpha051 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 050','ALPHA 051')

dll=core/'vm/dllimport.cpp'
bank.write_text(bank.read_text()+'\n'+(here/'scope.inc').read_text())
a='EXTERN_C void STDCALL GenericPInvokeCalliStubWorker('
edit(dll,a,(here/'vm.inc').read_text()+a)
edit(dll,'    GetILStubForCalli(pVASigCookie, NULL);','    Rd51Get(pVASigCookie, NULL, pUnmanagedTarget);')
a='PCODE GetILStubForCalli(VASigCookie *pVASigCookie, MethodDesc *pMD)\n{'
edit(dll,a,a+'''
    return Rd51Get(pVASigCookie,pMD,(PCODE)0);
}
static PCODE Rd51Get(VASigCookie *pVASigCookie, MethodDesc *pMD, PCODE target51)
{''')
a='    pTempILStub = JitILStub(pStubMD);\n\n    InterlockedCompareExchangeT<PCODE>(&pVASigCookie->pPInvokeILStub,'
edit(dll,a,'    {\n        Rd51Call scope51(pStubMD,pVASigCookie,target51);\n        pTempILStub = JitILStub(pStubMD);\n    }\n\n    InterlockedCompareExchangeT<PCODE>(&pVASigCookie->pPInvokeILStub,')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
