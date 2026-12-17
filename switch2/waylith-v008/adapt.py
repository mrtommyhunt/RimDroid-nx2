#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys, subprocess, shutil
r=Path(sys.argv[1])
here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-v007/adapt.py"),str(r)])
p=r/"src/coreclr/pal/src/map/libnx/mapping.cpp"
assert p.read_bytes()==(here.parent/"waylith-v006/source/mapping.cpp").read_bytes()
p.write_text(p.read_text()+"\n"+(here/"source/file_mapping.inc").read_text())
shutil.copyfile(here/"include/fixture_manifest.h",p.parent/"fixture_manifest.h")
p=r/"src/coreclr/pal/tests/libnx/host/main.cpp"
s=p.read_text()
assert s.count('extern "C" int WaylithThreadSmoke(FILE*);')==1
assert s.count('if (thread_code) code = thread_code;')==1
s=s.replace('extern "C" int WaylithThreadSmoke(FILE*);','extern "C" int WaylithThreadSmoke(FILE*);\nextern "C" int WaylithFileSmoke(FILE*);')
s=s.replace('if (thread_code) code = thread_code;','if (thread_code) code = thread_code;\n    int file_code = WaylithFileSmoke(waylith);\n    fprintf(waylith,"PAL assembly snapshot: %s (data only)\\n",file_code?"FAIL":"PASS");\n    if (file_code) code=file_code;')
s=s.replace("Waylith v0.0.7 linked","Waylith v0.0.8 linked").replace("file mapping and JIT not implemented","general descriptor mapping, GC synchronization and JIT not implemented")
assert "return code;" in s
p.write_text(s)
subprocess.check_call(["git","-C",str(r),"diff","--check"])
