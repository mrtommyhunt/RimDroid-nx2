# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha052/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha052','waylith-alpha053').replace('Waylith alpha052','Waylith alpha053').replace('Alpha052 X:','Alpha053 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 052','ALPHA 053')

pal=r/'src/native/libs/System.Native/pal_io.c'
shutil.copyfile(here/'asset53.h',pal.parent/'asset53.h')
pal.write_text('#include "asset53.h"\n'+pal.read_text())
for fn in ['int32_t SystemNative_Stat(const char* path, FileStatus* output)','int32_t SystemNative_LStat(const char* path, FileStatus* output)']:
    a=fn+'\n{'
    edit(pal,a,a+'\n    path=Rd53Path(path);')
a='    while ((result = open(path, flags, (mode_t)mode)) < 0 && errno == EINTR);'
edit(pal,a,'''#if defined(TARGET_LIBNX)
    if(!(flags & (O_WRONLY|O_RDWR|O_CREAT|O_TRUNC|O_APPEND))){
        const char* mapped53=Rd53Path(path);
        if(mapped53!=path){
            extern void Rd53Asset(void);
            Rd53Asset();
            path=mapped53;
        }
    }
#endif
'''+a)
with bank.open('a') as out:
    out.write('''
extern "C" void Rd53Asset(){
    WaylithStartupTrace("Alpha053 opening game folder Assets.zip read-only");
}
''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
