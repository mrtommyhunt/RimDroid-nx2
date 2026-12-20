# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha054/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha054','waylith-alpha056').replace('Waylith alpha054','Waylith alpha056').replace('Alpha054 X:','Alpha056 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 054','ALPHA 056')

maps=core/'pal/src/map/libnx'
for directory in (host,maps):
    shutil.copyfile(here/'size56.h',directory/'size56.h')
scan=host/'rd21inspect.h'
edit(scan,'namespace rd21 {','#include "size56.h"\nnamespace rd21 {')
a='    auto* b=(unsigned char*)malloc(298496);'
edit(scan,a,r'''    const long actual=rd56::measure(f);
    fprintf(out,"Alpha056 entry length=%ld supported=%d\n",actual,int(rd56::supported(actual)));
    fflush(out);
    if(!rd56::supported(actual)){fclose(f);return false;}
    const size_t length=static_cast<size_t>(actual);
    auto* b=(unsigned char*)malloc(length);''')
edit(scan,'fread(b,1,298496,f)==298496','fread(b,1,length,f)==length')
edit(scan,'Image image{b,298496};','Image image{b,length};')
edit(scan,'    free(b);return good;',r'''    fprintf(out,"Alpha056 entry metadata accepted=%d\n",int(good));
    fflush(out);
    free(b);return good;''')
catalog=maps/'catalog.h'
edit(catalog,'struct Rd22File {','#include "size56.h"\nstruct Rd22File {')
edit(catalog,'game=x.bytes==298496 && x.rows>=74;', 'game=rd56::supported(x.bytes) && x.rows>=74;')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
