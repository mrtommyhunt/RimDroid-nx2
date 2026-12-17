#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys, subprocess, shutil
r=Path(sys.argv[1])
here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-v006/adapt.py"),str(r)])
p=r/"src/coreclr/pal/src/thread/libnx/threadplatform.cpp"
assert '#include <switch/runtime/pthread.h>' in p.read_text()
shutil.copyfile(here/"source/threadplatform.cpp",p)
p=r/"src/coreclr/pal/tests/libnx/host/main.cpp"
s=p.read_text()
assert s.count('extern "C" int WaylithPalSmoke(FILE*);')==1
assert s.count('int code = WaylithPalSmoke(waylith);')==1
s=s.replace('extern "C" int WaylithPalSmoke(FILE*);','extern "C" int WaylithPalSmoke(FILE*);\nextern "C" int WaylithThreadSmoke(FILE*);')
s=s.replace('int code = WaylithPalSmoke(waylith);','int code = WaylithPalSmoke(waylith);\n    int thread_code = WaylithThreadSmoke(waylith);\n    fprintf(waylith,"PAL threading diagnostic: %s (native only)\\n",thread_code?"FAIL":"PASS");\n    if (thread_code) code = thread_code;')
s=s.replace("Waylith v0.0.6 linked","Waylith v0.0.7 linked")
p.write_text(s)
subprocess.check_call(["git","-C",str(r),"diff","--check"])
