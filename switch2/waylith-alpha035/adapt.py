# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha034/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp']:
    s=path.read_text()
    for prefix in ['waylith-alpha','Waylith alpha','Alpha']:
        if prefix=='Alpha': s=s.replace('Alpha034 X:','Alpha035 X:')
        else: s=s.replace(prefix+'034',prefix+'035')
    path.write_text(s)

jit=core/'vm/jitinterface.cpp'
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
edit(jit,'#include "common.h"','#include "common.h"\n'+guard+'''extern "C" void Rd35Compile(const char*,const char*,unsigned);
#endif''')
a='    m_jitManager->AllocCode<CodeHeader>(m_pMethodBeingCompiled,'
edit(jit,a,guard+'''    {
        auto* md35=m_pMethodBeingCompiled;
        auto* pe35=md35->GetModule()->GetPEAssembly();
        Rd35Compile(pe35 ? pe35->GetSimpleName() : "dynamic",
                    md35->IsDynamicMethod() ? "dynamic" : md35->GetName(),md35->GetMemberDef());
    }
#endif
'''+a)

bank=host/'bank.h'
a='    publish(arena.current().span,(uintptr_t)p,data,n);'
edit(bank,a,'''    if(ledger.count>=1100) WaylithStartupTrace("Alpha035 code publish begin");
'''+a+'''
    if(ledger.count>=1100) WaylithStartupTrace("Alpha035 code publish verified");''')
a='    if(links.count)publish(arena.current().islands,links.pool,stubs,links.count*16);'
edit(bank,a,r'''    if(ledger.count>=1100){
        char info35[160];
        snprintf(info35,sizeof info35,"Alpha035 publish thread=%x next=%zu bytes=%zu branches=%zu",
            unsigned(threadGetCurHandle()),size_t(ledger.count)+1,size_t(n),size_t(links.count));
        WaylithStartupTrace(info35);
    }
'''+a)
with bank.open('a') as out:
    out.write((here/'diagnostics.h').read_text())
io=r/'src/native/libs/System.Native/pal_io.c'
a='    while ((count = LibnxWrite(ToFileDescriptor(fd), buffer, (size_t)bufferSize)) < 0 && errno == EINTR);'
edit(io,a,'''    extern void Rd35Write(int,int,int,int,int);
    int number35 = ToFileDescriptor(fd);
    int saved35 = errno;
    struct stat status35;
    int console35 = (number35 == 1 || number35 == 2) &&
        (fstat(number35, &status35) != 0 || S_ISCHR(status35.st_mode));
    Rd35Write(number35,bufferSize,console35,-2,0);
    errno = saved35;
    if (console35) {
        static pthread_mutex_t lock35 = PTHREAD_MUTEX_INITIALIZER;
        pthread_mutex_lock(&lock35);
        int sink35;
        do {
            sink35 = open("sdmc:/switch/waylith-alpha035-console.log",O_WRONLY|O_CREAT|O_APPEND,0600);
        } while (sink35 < 0 && errno == EINTR);
        count = -1;
        if (sink35 >= 0) {
            do {
                count = write(sink35,buffer,(size_t)bufferSize);
            } while (count < 0 && errno == EINTR);
        }
        int err35 = errno;
        if (sink35 >= 0) close(sink35);
        pthread_mutex_unlock(&lock35);
        errno = err35;
    } else {
    '''+a+'''
    }
    int result35 = count < 0 ? errno : 0;
    Rd35Write(number35,bufferSize,console35,(int)count,result35);
    errno = count < 0 ? result35 : saved35;''')

if os.environ.get('REUSE')=='1':
    prior=Path('/work/reuse34/switch/waylith-alpha022-runtime')
    dest=r/'artifacts/bin/coreclr/libnx.arm64.Release/IL'
    dest.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(prior/'System.Private.CoreLib.dll',dest/'System.Private.CoreLib.dll')
    edit(r/'eng/libnx/build.py',"        run([ROOT / 'build.sh', '-s', 'clr.corelib+libs.sfx', *common, '/p:RuntimeFlavor=CoreCLR'], cwd=ROOT, env=env)",
         "        print('Reusing verified Alpha034 managed libraries')")
    path=host/'build.py'
    s=path.read_text()
    i=s.index("    sdk = json.loads((repo/'global.json')",s.index("shutil.copyfile(corelib, managed / corelib.name)"))
    j=s.index("with (output/'qcall-validation.json')",i)
    path.write_text(s[:i]+f"    shutil.copyfile('{prior}/Probe.dll', managed/'Probe.dll')\n"+s[j:])
subprocess.check_call(['git','-C',str(r),'diff','--check'])
