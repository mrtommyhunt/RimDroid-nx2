# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha042/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha042','waylith-alpha043').replace('Waylith alpha042','Waylith alpha043').replace('Alpha042 X:','Alpha043 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 042','ALPHA 043')

guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
jit=core/'vm/jitinterface.cpp'

shutil.copyfile(here/'signal43.h',core/'vm/signal43.h')
a='static TADDR UnsafeJitFunctionWorker('
edit(jit,a,guard+(here/'vm43.inc').read_text()+'\n#endif\n'+a)
a='    Rd42PlatformScope platform42(methodInfo,ftn);'
edit(jit,a,a+'\n    Rd43SignalScope signal43(methodInfo,ftn);')
with bank.open('a') as out:
    out.write(r'''
extern "C" void Rd43Signal(unsigned match,const uint8_t* sig,unsigned len,unsigned clauses){
    char line[220],hex[65]={};
    for(unsigned i=0;sig && i<len && i<32;++i)snprintf(hex+2*i,3,"%02x",unsigned(sig[i]));
    snprintf(line,sizeof line,"Alpha043 Waylith POSIX registration skipped=%u signature=%s EH=%u",match,hex,clauses);
    WaylithStartupTrace(line);
    if(rd38DisplayOwner.load()==threadGetCurHandle())
        rd38Draw(match?"Desktop signal handlers skipped":"Signal registration signature differs");
}
extern "C" void Rd43Io(const char* op,const char* path,int fd,int flags,int error){
    char line[400];
    snprintf(line,sizeof line,"Alpha043 IO thread=%x op=%s fd=%d flags=0x%x errno=%d path=%.240s",
        unsigned(threadGetCurHandle()),op,fd,unsigned(flags),error,path?path:"-");
    WaylithStartupTrace(line);
}
''')
io=r/'src/native/libs/System.Native/pal_io.c'
for anchor,condition,params in [
    ('    while ((result = open(path, flags, (mode_t)mode)) < 0 && errno == EINTR);',
     'result<0 || (flags & (O_WRONLY|O_RDWR|O_CREAT))','"open",path,result,flags,result<0?saved43:0'),
    ('    while ((count = pwrite(ToFileDescriptor(fd), buffer, (uint32_t)bufferSize, (off_t)fileOffset)) < 0 && errno == EINTR);',
     'count<0','"pwrite",NULL,ToFileDescriptor(fd),0,saved43')]:
    edit(io,anchor,anchor+'''
#if defined(TARGET_LIBNX)
    if ('''+condition+''') {
        extern void Rd43Io(const char*,const char*,int,int,int);
        int saved43=errno;
        Rd43Io('''+params+''');
        errno=saved43;
    }
#endif''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
