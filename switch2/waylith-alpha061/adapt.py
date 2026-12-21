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
    path.write_text(s.replace('waylith-alpha058','waylith-alpha061').replace('Waylith alpha058','Waylith alpha061').replace('Alpha058 X:','Alpha061 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 058','ALPHA 061')

shutil.copyfile(here/'font59.h',host/'font59.h')
edit(bank,'#include "interop.h"','#include "interop.h"\n#include "font59.h"')
a='    bool allowed=env49 || free40 || (!shared && rd33::allowed(image,lib,name)) ||'
edit(bank,a,r'''    const bool font59=rd59::allow(image,target36,shared!=nullptr,token,lib,name,sig40,len40);
    if(rd59::eq(lib,"imgui_freetype") || rd59::eq(lib,"imgui")){
        fprintf(output,"Alpha061 UI stub %s/%s token=%08x allowed=%d signature=",lib,name?name:"?",token,int(font59));
        for(unsigned j=0;sig40 && j<len40 && j<40;j++)fprintf(output,"%02x",unsigned(sig40[j]));
        fprintf(output," owner=%s stub=%s shared=%d bytes=%u\n",image?image:"?",target36?target36:"?",int(shared!=nullptr),unsigned(len40));fflush(output);
    }
    bool allowed=font59 || env49 || free40 || (!shared && rd33::allowed(image,lib,name)) ||''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
