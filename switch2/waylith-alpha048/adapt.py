# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha047/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha047','waylith-alpha048').replace('Waylith alpha047','Waylith alpha048').replace('Alpha047 X:','Alpha048 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 047','ALPHA 048')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
jit=core/'vm/jitinterface.cpp'

shutil.copyfile(here/'audio48.h',core/'vm/audio48.h')
a='static TADDR UnsafeJitFunctionWorker('
edit(jit,a,guard+(here/'vm48.inc').read_text()+'\n#endif\n'+a)
a='    Rd47Scope console47(methodInfo,ftn);'
edit(jit,a,a+'\n    Rd48Scope audio48(methodInfo,ftn);')
main=host/'main.cpp'
edit(main,'X: skip verified signal calls    R + X: helper comparison','X: silent startup    R + X: alternate signal handling, also silent')
a='extern "C" void Rd35Compile(const char* assembly,const char* method,unsigned token){'
edit(bank,a,r'''static std::atomic<bool> rd48Pending{false};
extern "C" void Rd48Audio(unsigned silent,const uint8_t* sig,unsigned len){
    char line[160],hex[65]={};
    for(unsigned i=0;sig && i<len && i<32;++i)snprintf(hex+2*i,3,"%02x",unsigned(sig[i]));
    snprintf(line,sizeof line,"Alpha048 InitializeAudio silent=%u signature=%s",silent,hex);
    WaylithStartupTrace(line);
    rd48Pending.store(silent!=0);
}
'''+a+r'''
    if(rd48Pending.load() && threadGetCurHandle()==rd12::startup &&
       !(assembly && !strcmp(assembly,"Waylith") && token==0x06000149)){
        rd48Pending.store(false);
        char msg48[225];
        snprintf(msg48,sizeof msg48,"Alpha048 next compilation after audio %.80s::%.80s token=%08x",
            assembly?assembly:"?",method?method:"?",token);
        WaylithStartupTrace(msg48);
    }''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
