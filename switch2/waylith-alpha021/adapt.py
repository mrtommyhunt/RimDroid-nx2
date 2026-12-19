#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys,subprocess,shutil
here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha020/adapt.py'),str(r)])
root=r/'src/coreclr'
host=root/'pal/tests/libnx/host'
shutil.copyfile(here/'inspect.h',host/'rd21inspect.h')
def once(s,a,b):
    if s.count(a)!=1:raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def patch(path,fn):path.write_text(fn(path.read_text().replace('alpha020','alpha021').replace('Alpha020','Alpha021')))
def bank(s):
    s=once(s,'return rd19.selected?rdCases','return rd19.selected==8?"Graphics":rd19.selected?rdCases')
    s=once(s,'Rd19Verify(base,bytes,rd19.selected)','Rd19Verify(base,bytes,rd19.selected==8?9:rd19.selected)')
    a='extern "C" const void* Rd19Resolver(const char* library,const char* entry){'
    s=once(s,a,'''extern "C" int rd21Present(FILE*,int,int);
extern "C" int Rd21Frame(int index,int state){
    static int next=0;
    Rd15Gate();
    rd12::require(rd19.selected==8 && rd19.mainSeen && !rd19.nativeSeen &&
        ((index==next && index<600 && state>=0 && state<512 && (state&255)<120) ||
        (index==-1 && next>0 && state==0)),"BLOCKED: graphics callback contract");
    int result=rd21Present(output,index,state);
    if(index==-1)rd19.nativeSeen=result==0;
    else if(result>=0)++next;
    return result;
}
'''+a+'''
    if(library && entry && !strcmp(library,"WaylithLocal") && !strcmp(entry,"Rd21Frame")){
        Rd15Gate();
        rd12::require(rd19.selected==8 && rd18.module,"BLOCKED: unexpected graphics import");
        return reinterpret_cast<const void*>(&Rd21Frame);
    }''')
    a='    require(ledger.canAdd(entry,links.size,token),"BLOCKED: method token or ledger bounds");'
    return once(s,a,'''    if(!ledger.canAdd(entry,links.size,token)){
        fprintf(output,"Rejected token=%zx methods=%zu entry=%p bytes=%zu previousEnd=%p\\n",
            size_t(token),ledger.count,(void*)entry,links.size,
            ledger.count?(void*)(ledger.entries[ledger.count-1].pc+ledger.entries[ledger.count-1].bytes):nullptr);
    }
'''+a)
def main(s):
    s=once(s,'#include "bank.h"','#include "bank.h"\n#include "rd21inspect.h"')
    a='    if(!code) code=alphaGamePreflight(waylith, gameRoot);'
    s=once(s,a,a+'''
    if(!code && alphaStage(waylith,"RimWorld CLI metadata audit only")){
        bool matched=rd21::scan(waylith,gameRoot);
        if(!alphaStage(waylith,matched?"Entry metadata matched; game execution gated on engine compatibility":
            "Target unavailable or metadata mismatch; diagnostic cases only"))svcExitProcess();
    }''')
    s=once(s,'        bool attempt=false;','''        bool attempt=false;
        rd19.selected=8;
        puts("Graphics test only. A changes colour and + ends the test.");''')
    s=once(s,'?7:1))%8','?8:1))%9')
    s=once(s,'rd19.selected==7?8:7','rd19.selected>=7?8:7')
    return s
def build(s):
    return once(s,"'-lkaihen', '-lnx',","'/work/display/bridge.o', '-lvulkan', '-lkaihen', '-lnx',")
patch(host/'main.cpp',main)
patch(host/'bank.h',bank)
patch(host/'suite.h',lambda s:s.replace('id>7','id>8').replace('selected<=7','selected<=8').replace('selected!=7 || nativeSeen','selected<7 || nativeSeen'))
patch(host/'alpha_journal.h',lambda s:s)
patch(host/'build.py',build)
patch(root/'pal/src/map/libnx/mapping.cpp',lambda s:s.replace('id>8||size!=rdCases','id>9||size!=rdCases').replace('id<=8;id++','id<=9;id++'))
subprocess.check_call(['git','-C',str(r),'diff','--check'])
