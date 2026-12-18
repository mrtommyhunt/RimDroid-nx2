#!/usr/bin/env python3
from pathlib import Path
import sys, subprocess, shutil
r=Path(sys.argv[1]);here=Path(__file__).resolve().parent
subprocess.check_call([sys.executable,str(here.parent/"waylith-v008/adapt.py"),str(r)])
p=r/"src/coreclr/pal/src/map/libnx/mapping.cpp"
shutil.copyfile(here/"source/generated_mapping.cpp",p)
shutil.copyfile(here/"include/fixture_manifest.h",p.parent/"fixture_manifest.h")
p=r/"src/coreclr/pal/tests/libnx/host/main.cpp";s=p.read_text()
assert s.count('extern "C" int WaylithFileSmoke(FILE*);')==1
assert s.count('if (file_code) code=file_code;')==1
s=s.replace('extern "C" int WaylithFileSmoke(FILE*);','extern "C" int WaylithFileSmoke(FILE*);\nextern "C" int WaylithDescriptorSmoke(FILE*);\nextern "C" int WaylithSyncSmoke(FILE*);')
s=s.replace('if (file_code) code=file_code;','if (file_code) code=file_code;\n    int fd_code=WaylithDescriptorSmoke(waylith);\n    int sync_code=WaylithSyncSmoke(waylith);\n    fprintf(waylith,"PAL descriptor=%d native sync=%d (not managed)\\n",fd_code,sync_code);\n    if(fd_code||sync_code) code=1;')
s=s.replace("Waylith v0.0.8 linked","Waylith v0.0.9 linked").replace("general descriptor mapping, GC synchronization and JIT not implemented","general descriptor semantics, GC suspension and JIT not implemented")
assert "return code;" in s
p.write_text(s)
subprocess.check_call(["git","-C",str(r),"diff","--check"])
