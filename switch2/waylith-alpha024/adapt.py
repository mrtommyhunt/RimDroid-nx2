# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import shutil, subprocess, sys
here=Path(__file__).resolve().parent

def bank(s):
    def once(a,b):
        nonlocal s
        if s.count(a)!=1: raise ValueError((a,s.count(a)))
        s=s.replace(a,b)
    for key in ['n+=','span.capacity=n-','islands.capacity=','islands.extend(islands.base,']:
        once(key+'RdBranches::bytes',key+'RdBranches::poolBytes')
    once('    uintptr_t dest=links.add',r'''    if(!RdBranches::fits(islands.end,islands.capacity,links.count+1)){
        fprintf(output,"Alpha024 BRANCH26 used=%zu total=%zu pending=%zu methodLimit=%zu\n",
            islands.end/16,islands.capacity/16,links.count+1,size_t(RdBranches::slots));
        fflush(output);
        require(false,links.count>=RdBranches::slots?"BLOCKED: method branch limit":"BLOCKED: shared branch pool exhausted or misaligned");
    }
    uintptr_t dest=links.add''')
    once('    require(dest!=0 && links.count*16<=islands.capacity-islands.end,"BLOCKED: BRANCH26 bounds, opcode, duplicate or capacity");',r'''    if(!dest){
        fprintf(output,"Alpha024 BRANCH26 rejected site=%p write=%p target=%p op=%08x pending=%zu\n",
            site,write,target,op,links.count);
        fflush(output);
    }
    require(dest!=0 && RdBranches::fits(islands.end,islands.capacity,links.count),
        "BLOCKED: BRANCH26 site, opcode, reach or duplicate");''')
    once('    require(mine() && published.load(std::memory_order_acquire)==ledger.count &&',
         r'''    if(mine() && (ledger.count%64==0 || ledger.count>=RdLedger::limit)){
        fprintf(output,"Alpha024 methods=%zu/%zu branches=%zu/%zu\n",
            ledger.count,size_t(RdLedger::limit),islands.end/16,islands.capacity/16);
        fflush(output);
    }
    require(mine() && published.load(std::memory_order_acquire)==ledger.count &&''')
    return s

if __name__=='__main__':
    r=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha023/adapt.py'),str(r)])
    root=r/'src/coreclr/pal'
    host=root/'tests/libnx/host'
    for name in ['ledger.h','branches.h']:shutil.copyfile(here/name,host/name)
    path=host/'bank.h'
    path.write_text(bank(path.read_text()))
    for path in [host/'main.cpp',host/'alpha_journal.h',root/'src/map/libnx/catalog.h']:
        path.write_text(path.read_text().replace('waylith-alpha022-game','waylith-alpha024-game')
            .replace('Waylith alpha023','Waylith alpha024').replace('Alpha023','Alpha024')
            .replace('No private Alpha022','No private Alpha024'))
    subprocess.check_call(['git','-C',str(r),'diff','--check'])
