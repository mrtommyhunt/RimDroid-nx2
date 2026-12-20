# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha041/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha041','waylith-alpha042').replace('Waylith alpha041','Waylith alpha042').replace('Alpha041 X:','Alpha042 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 041','ALPHA 042')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
jit=core/'vm/jitinterface.cpp'
shutil.copyfile(here/'platform42.h',core/'vm/platform42.h')
a='static TADDR UnsafeJitFunctionWorker('
edit(jit,a,guard+(here/'vm42.inc').read_text()+'\n#endif\n'+a)
a='    CorJitResult res;\n    PBYTE nativeEntry = NULL;\n    uint32_t sizeOfCode = 0;'
edit(jit,a,guard+'    Rd42PlatformScope platform42(methodInfo,ftn);\n#endif\n'+a)
with bank.open('a') as out:
    out.write('''
extern "C" void Rd42Stage(unsigned matched){
    WaylithStartupTrace(matched?"Alpha042 Brutal.Platform Linux branch selected for compilation":"Alpha042 platform shape mismatch; original IL retained");
    if(rd38DisplayOwner.load()==threadGetCurHandle())
        rd38Draw(matched?"Preparing Linux compatibility path":"Platform check differs");
}
''')
a='    rd38Progress(assembly,method);'
edit(bank,a,'''    if(assembly && method && !strcmp(assembly,"Waylith") && token==0x0600214d)
        WaylithStartupTrace("Alpha042 reached settings compilation after profiler probe");
'''+a)
a='    WaylithStartupTrace(line);\n}\nextern "C" void Rd41Reference'
edit(bank,a,'''    WaylithStartupTrace(line);
    if(msg && strstr(msg,"WaylithClr.SelfProfiler"))
        WaylithStartupTrace("Alpha042 optional profiler type absent; tracing subsequent startup");
    if(hr==0x80131534 && rd38DisplayOwner.load()==threadGetCurHandle())
        rd38Draw("Engine initialization exception - see log");
}
extern "C" void Rd41Reference''')
if os.environ.get('MODE')=='incremental':
    tool=r/'eng/libnx/build.py'
    a="        run(['bash', source / 'configure', '--disable-tests', '--disable-samples'], cwd=host, env=host_env)"
    edit(tool,a,"        host_env.update(CFLAGS='-O0 -g0', CXXFLAGS='-O0 -g0')\n"+a.replace("'--disable-tests'","'--disable-extras', '--disable-icuio', '--disable-tests'"))
    cached=Path('/work/icu-cache')
    if (cached/'source-manifest.json').is_file() and (cached/'share/icu/77.1/icudt77l.dat').is_file():
        subprocess.check_call(['sha256sum','--quiet','-c','SHA256SUMS'],cwd=cached)
        shutil.copytree(cached,r/'artifacts/horizon/icu',symlinks=True,ignore=shutil.ignore_patterns('SHA256SUMS'))
        print('Alpha042 ICU cache staged for upstream toolchain identity check')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
