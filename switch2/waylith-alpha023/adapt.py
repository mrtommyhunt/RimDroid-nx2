# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys, subprocess, shutil
here=Path(__file__).resolve().parent

def patch(path,changes):
    s=path.read_text()
    for old,new,n in changes:
        if s.count(old)!=n:
            raise ValueError((path,old,s.count(old),n))
        s=s.replace(old,new)
    path.write_text(s)

def apply(root):
    host=root/'pal/tests/libnx/host'
    shutil.copyfile(here/'ledger.h',host/'ledger.h')
    patch(root/'vm/jitinterface.cpp',[
        ('Rd14Begin(size_t,uintptr_t','Rd14Begin(size_t,unsigned,uintptr_t',1),
        ('Rd14Begin(m_pMethodBeingCompiled->GetMemberDef(),rdStart', '''Rd14Begin(m_pMethodBeingCompiled->GetMemberDef(),
        (m_pMethodBeingCompiled->GetModule()->IsSystem()?1u:0u) |
        (m_pMethodBeingCompiled->IsDynamicMethod()?2u:0u) |
        (m_pMethodBeingCompiled->IsILStub()?4u:0u),rdStart''',1)])
    patch(host/'bank.h',[
        ('static size_t tokenNow;', 'static size_t tokenNow;\nstatic unsigned kindNow;',1),
        ('Rd14Begin(size_t token,uintptr_t','Rd14Begin(size_t token,unsigned kind,uintptr_t',1),
        ('    if(!ledger.canAdd',r'''    if(token==0x06000000){
        fprintf(output,"Alpha023 nil MethodDef system=%u dynamic=%u ILStub=%u methods=%zu bytes=%zu\n",
            kind&1u,(kind>>1)&1u,(kind>>2)&1u,ledger.count,links.size);
        fflush(output);
    }
    if(!ledger.canAdd''',1),
        ('ledger.canAdd(entry,links.size,token)','ledger.canAdd(entry,links.size,token,kind)',2),
        ('tokenNow=token;', 'tokenNow=token;\n    kindNow=kind;',1),
        ('ledger.add(entry,meta.hotSize,tokenNow)','ledger.add(entry,meta.hotSize,tokenNow,kindNow)',1)])
    # Keep the Alpha022 data paths and catalog format for existing installs.
    for name in ['main.cpp','alpha_journal.h']:
        path=host/name
        path.write_text(path.read_text().replace('Waylith alpha022','Waylith alpha023').replace('Alpha022 X:', 'Alpha023 X:').replace('Alpha022 game unavailable','Alpha023 game unavailable'))

if __name__=='__main__':
    r=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha022/adapt.py'),str(r)])
    apply(r/'src/coreclr')
    subprocess.check_call(['git','-C',str(r),'diff','--check'])
