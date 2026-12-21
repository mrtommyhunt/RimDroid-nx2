# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha057/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha057','waylith-alpha058').replace('Waylith alpha057','Waylith alpha058').replace('Alpha057 X:','Alpha058 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 057','ALPHA 058')

# Verify both native page size sources before changing the System.Native query.
native=r/'src/native/libs/System.Native'
def pinned(path):
    return subprocess.check_output(['git','-C',str(r),'show','HEAD:src/coreclr/pal/src/'+path],text=True)
sysinfo=pinned('misc/sysinfo.cpp')
mapping=pinned('map/libnx/mapping.cpp')
for path in ['misc/sysinfo.cpp','map/libnx/mapping.cpp']:
    print('Alpha058 adapted PAL',path,[line.strip()[:110] for line in (core/'pal/src'/path).read_text().splitlines() if 'pagesize =' in line or 'size_t Page ' in line][:5])
if '#if defined(TARGET_LIBNX)\n    pagesize = 4096;' not in sysinfo or 'constexpr size_t Page = 4096;' not in mapping:
    raise ValueError('libnx page size changed, review System.Native')
io=native/'pal_io.c'
a='int64_t SystemNative_SysConf(int32_t name)\n{\n    #if !defined(TARGET_LIBNX)'
edit(io,a,'''int64_t SystemNative_SysConf(int32_t name)
{
    #if defined(TARGET_LIBNX)
    if (name == PAL_SC_PAGESIZE)
    {
        extern void Rd58PageQuery(void);
        const int previous = errno;
        Rd58PageQuery();
        errno = previous;
        return 4096;
    }
    #else''')
with bank.open('a') as out:
    out.write('''
extern "C" void Rd58PageQuery(){
    static std::atomic_flag seen58=ATOMIC_FLAG_INIT;
    if(!seen58.test_and_set())WaylithStartupTrace("Alpha058 SystemNative_SysConf PAL_SC_PAGESIZE=4096");
}
''')
a='    rd38Progress(assembly,method);'
edit(bank,a,'''    if(assembly && method && !strcmp(assembly,"Waylith") && (token==0x06000387 || token==0x06000352)){
        WaylithStartupTrace(token==0x06000387?"Alpha058 compiling GuardPages initializer":"Alpha058 compiling Waylith allocator");
    }
'''+a)
subprocess.check_call([sys.executable,str(here/'test.py'),str(io)])
subprocess.check_call(['git','-C',str(r),'diff','--check'])
