#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys, subprocess, shutil
r=Path(sys.argv[1]); here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-v009/adapt.py"),str(r)])
p=r/"src/coreclr/pal/tests/libnx/host/main.cpp"
shutil.copyfile(here/"source/alpha_journal.h",p.parent/"alpha_journal.h")
s=p.read_text()
def once(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
once('extern "C" int WaylithPalSmoke(FILE*);','#include "alpha_journal.h"\nextern "C" int WaylithPalSmoke(FILE*);')
once('fopen("sdmc:/rimdroid-nx2-waylith.log", "a")','alphaOpen(alphaLog, "linked CoreCLR alpha preflight")')
for name in ("WaylithPalSmoke","WaylithThreadSmoke","WaylithFileSmoke","WaylithDescriptorSmoke","WaylithSyncSmoke"):
    old=name+"(waylith)"
    assert s.count(old)==1,old
    s=s.replace(old,'(alphaStage(waylith, "'+name+'") ? '+old+' : 1)')
once("fflush(waylith); fclose(waylith); return code;",'if(!code) code=alphaGamePreflight(waylith, gameRoot);\n    alphaEnd(waylith, code?"clean exit after preflight failure":"clean exit; runtime gated"); return code;')
p.write_text(s)
subprocess.check_call(["git","-C",str(r),"diff","--check"])
