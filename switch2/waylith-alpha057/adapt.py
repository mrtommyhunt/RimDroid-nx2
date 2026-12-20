# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha056/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha056','waylith-alpha057').replace('Waylith alpha056','Waylith alpha057').replace('Alpha056 X:','Alpha057 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 056','ALPHA 057')
edit(bank,'rd38Draw("Preparing logging")','rd38Draw("Preparing graphics and logging")') if 'rd38Draw("Preparing logging")' in bank.read_text() else None
a='    rd38Progress(assembly,method);'
edit(bank,a,'''    if(assembly && method && (!strcmp(assembly,"Brutal.ImGui") || !strcmp(assembly,"Brutal.Slang") ||
       (!strcmp(assembly,"Waylith") && (!strcmp(method,"CompileProgram") || !strcmp(method,"ComputeKeyHash") || !strcmp(method,"ProbeJob"))))){
        char line57[180];snprintf(line57,sizeof line57,"Alpha057 graphics JIT %.64s::%.80s",assembly,method);WaylithStartupTrace(line57);
    }
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
