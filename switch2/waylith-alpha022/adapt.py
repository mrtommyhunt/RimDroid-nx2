# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import subprocess,sys,shutil
here=Path(__file__).resolve().parent
def once(s,a,b):
    if s.count(a)!=1:raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def bank(s):
    s=once(s,'#include "suite.h"', '''extern "C" bool Rd22Open(FILE*);
extern "C" bool Rd22Authorize(const void*,size_t,unsigned,bool);
extern "C" const void* Rd22Import(const char*,const char*);
static bool rd22Game=false,rd22Main=false;
#include "suite.h"''')
    s=once(s,'WaylithStartupTrace(stages[n]);','''static const char* gameStages[]={"Game LoadAssembly","Game arguments","Game ExecuteMainMethod"};
    WaylithStartupTrace(rd22Game?gameStages[n]:stages[n]);''')
    s=once(s,'    bool verified=rd19.selected?', '''    if(rd22Game){
        rd12::require(rd18.bind(module,Rd22Authorize(base,bytes,0x0600004a,true)),"BLOCKED: entry SHA256 or RO mismatch");
        WaylithStartupTrace("RimWorld.dll loaded with verified read-only snapshot");
        return;
    }
    bool verified=rd19.selected?''')
    s=once(s,'    if(module!=rd18.module){','''    if(rd22Game){
        bool entry=module==rd18.module;
        if(!rd18.started || !rd18.module || !module || !Rd22Authorize(base,bytes,token,entry)){
            fprintf(output,"Game rejected token=%08x image bytes=%zu entry=%d\\n",token,bytes,int(entry));
            rd12::require(false,"BLOCKED: unverified game module or method");
        }
        if(entry && token==0x0600004a && !rd22Main){
            rd22Main=true;WaylithStartupTrace("Program.Main JIT request verified; execution unconfirmed");
        }
        return true;
    }
    if(module!=rd18.module){''')
    a='extern "C" const void* Rd19Resolver(const char* library,const char* entry){'
    return once(s,a,a+'\n    if(rd22Game){Rd15Gate();return Rd22Import(library,entry);}')
def main(s):
    s=once(s,'#include "rd21inspect.h"','#include "rd21inspect.h"\n#include <unistd.h>\n#include <sys/stat.h>')
    a=s.index('    if(!code) code=alphaGamePreflight')
    b=s.index('    if(!code) code=alphaStage(waylith,"actual registry',a)
    s=s[:a]+'''    const char* staged="sdmc:/switch/waylith-alpha022-game";
    struct stat info22{};
    bool ready22=false;
    if(!code && !stat("sdmc:/switch/waylith-alpha022-game/assemblies.sha256",&info22)){
        ready22=!alphaGamePreflight(waylith,staged) && rd21::scan(waylith,staged) &&
            !stat("sdmc:/switch/waylith-alpha022-game/Data/Core",&info22) && S_ISDIR(info22.st_mode);
        if(!alphaStage(waylith,ready22?"Game metadata matched; X can request startup":"Staged game rejected"))svcExitProcess();
    }else if(!code){
        alphaGamePreflight(waylith,gameRoot);
        rd21::scan(waylith,gameRoot);
        if(!alphaStage(waylith,"No private Alpha022 installation; diagnostics only"))svcExitProcess();
    }
'''+s[b:]
    s=once(s,'puts("Alpha022: Y attempts guarded CoreCLR initialization; + exits. No game execution.");','puts(ready22?"Alpha022 X: attempt RimWorld startup":"Alpha022 game unavailable. Check preparation and log.");')
    s=once(s,'Graphics test only.', 'Y defaults to graphics diagnostic.')
    s=once(s,'            if(down&HidNpadButton_Y)', '''            if(ready22 && (down&HidNpadButton_X)){
                if(!Rd22Open(waylith)){alphaStage(waylith,"Game index rejected");break;}
                rd22Game=true;attempt=true;break;
            }
            if(down&HidNpadButton_Y)''')
    s=once(s,'const char* root="/switch/waylith-alpha022-runtime";','''const char* root=rd22Game?"/switch/waylith-alpha022-game":"/switch/waylith-alpha022-runtime";
            if(rd22Game && (chdir(staged) || setenv("HOME",root,1) || setenv("XDG_CONFIG_HOME",root,1) || setenv("XDG_DATA_HOME",root,1))){
                output=nullptr;alphaEnd(waylith,"Game working directory failed");return 1;
            }''')
    s=once(s,'root,rdName());','root,rd22Game?"RimWorld":rdName());')
    s=once(s,'"/switch/waylith-alpha022-runtime/","true"', 'rd22Game?"/switch/waylith-alpha022-game/":"/switch/waylith-alpha022-runtime/","true"')
    s=once(s,'rd19.selected>=7?8:7','(rd22Game||rd19.selected>=7)?8:7')
    s=once(s,'WaylithStartupTrace("Probe: calling','WaylithStartupTrace(rd22Game?"Calling coreclr_execute_assembly for RimWorld.dll":"Probe: calling')
    s=once(s,'fprintf(waylith,"Probe HRESULT=', 'fprintf(waylith,"%s HRESULT=')
    s=once(s,'(unsigned)hr,answer,ledger.count','rd22Game?"RimWorld":"Probe",(unsigned)hr,answer,ledger.count')
    s=once(s,'pass=rd19.pass','if(rd22Game){WaylithStartupTrace(rd22Main?"Game host returned after Main compilation request":"Game host returned without Main JIT evidence");}\n                else {pass=rd19.pass')
    s=once(s,'unexpected result");','unexpected result");}')
    return once(s,'alphaEnd(waylith,pass?', 'alphaEnd(waylith,rd22Game?"Game startup attempt ended; no automatic menu verdict":pass?')
def mapper(s):
    s=once(s,'static bool alphaKnownRuntime', '#include "catalog.h"\nstatic bool alphaKnownRuntime')
    s=once(s,'&&!rd19Size(bytes)', '&&!rd19Size(bytes)&&!rd22Size(bytes)')
    return once(s,'||rd19Case(all,bytes)','||rd19Case(all,bytes)||rd22Match(all,bytes)>=0')
if __name__=='__main__':
    r=Path(sys.argv[1])
    subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha021/adapt.py'),str(r)])
    root=r/'src/coreclr'
    host=root/'pal/tests/libnx/host'
    pal=root/'pal/src/map/libnx'
    shutil.copyfile(here/'catalog.h',pal/'catalog.h')
    for path,fn in [(host/'main.cpp',main),(host/'bank.h',bank),(host/'alpha_journal.h',lambda s:s.replace('GAME BOOT BLOCKED','PREFLIGHT ONLY')),(pal/'mapping.cpp',mapper)]:
        path.write_text(fn(path.read_text().replace('alpha021','alpha022').replace('Alpha021','Alpha022')))
    subprocess.check_call(['git','-C',str(r),'diff','--check'])
