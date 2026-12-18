#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys, subprocess, shutil
r=Path(sys.argv[1]);here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-alpha001/adapt.py"),str(r)])
p=r/"src/coreclr/pal/src/map/libnx/mapping.cpp"
shutil.copyfile(here/"source/generated_mapping.cpp",p)
p=r/"src/coreclr/pal/tests/libnx/host/main.cpp"
shutil.copyfile(here/"source/alpha_journal.h",p.parent/"alpha_journal.h")
shutil.copyfile(here/"source/gc_prereq.h",p.parent/"gc_prereq.h")
s=p.read_text();anchor='#include "alpha_journal.h"'
assert s.count(anchor)==1
s=s.replace(anchor,anchor+'\n#include "gc_prereq.h"\nextern "C" int WaylithRuntimeSnapshot(FILE*);')
anchor='if(!code) code=alphaGamePreflight(waylith, gameRoot);'
assert s.count(anchor)==1
s=s.replace(anchor,'''if(!code && alphaStage(waylith,"source-built runtime snapshot")) code=WaylithRuntimeSnapshot(waylith);
    if(!code && alphaStage(waylith,"GC owned thread prerequisite")) code=WaylithGcPrereq(waylith);
    '''+anchor)
p.write_text(s)
subprocess.check_call(["git","-C",str(r),"diff","--check"])
