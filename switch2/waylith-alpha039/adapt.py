# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha038/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha038','waylith-alpha039').replace('Waylith alpha038','Waylith alpha039').replace('Alpha038 X:','Alpha039 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 038','ALPHA 039')
with bank.open('a') as out:
    out.write('''
extern "C" void Rd39Display(int ok){
    if(rd38DisplayOwner.load()==threadGetCurHandle())
        rd38Draw(ok?"Image decoded":"Image decode failed");
}
''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
