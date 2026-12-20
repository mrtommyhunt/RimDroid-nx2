# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha045/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha045','waylith-alpha046').replace('Waylith alpha045','Waylith alpha046').replace('Alpha045 X:','Alpha046 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 045','ALPHA 046')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
jit=core/'vm/jitinterface.cpp'

shutil.copyfile(here/'caller46.h',core/'vm/caller46.h')
edit(jit,(here.parent/'waylith-alpha045/vm45.inc').read_text().strip(),(here/'vm46.inc').read_text().strip())
edit(jit,'    Rd44SignalScope signal44(methodInfo,ftn);','    Rd46Scope signal46(methodInfo,ftn);')
main=host/'main.cpp'
edit(main,'X: token constructor    Hold R + X: parameterless comparison','X: skip verified signal calls    R + X: helper comparison')
a='extern "C" void Rd35Compile(const char* assembly,const char* method,unsigned token){'
edit(bank,a,r'''static std::atomic<unsigned> rd46Watch{0};
extern "C" void Rd46Event(unsigned stage,unsigned count,unsigned unexpected){
    const char* labels[]={"Caller shape mismatch","Desktop signal calls skipped","Signal helper returns no registration",
        "Original signal helper reached","Comparing signal helper"};
    char msg[200];
    snprintf(msg,sizeof msg,"Alpha046 signal stage=%u sites=%u opcode=0x%x %s",stage,count,unexpected,labels[stage]);
    WaylithStartupTrace(msg);
    if(rd38DisplayOwner.load()==threadGetCurHandle())rd38Draw(labels[stage]);
    rd46Watch.store(stage==1 || stage==2 ? stage : 0);
}
''' +a+r'''
    if(threadGetCurHandle()==rd12::startup && rd46Watch.load() && token!=0x060020be && token!=0x060020c9){
        unsigned previous=rd46Watch.exchange(0);
        char msg46[220];
        snprintf(msg46,sizeof msg46,"Alpha046 next main-thread compilation after stage=%u %.72s::%.80s token=%08x",
            previous,assembly?assembly:"?",method?method:"?",token);
        WaylithStartupTrace(msg46);
    }''')
edit(bank,'extern "C" unsigned Rd45Phase(){return rd45Phase.load();}',
    'extern "C" unsigned Rd45Phase(){return rd46Watch.load();}')
trace=host/'trace.cpp'
edit(trace,'Alpha045 native fault registration phase','Alpha046 native fault signal stage')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
