#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import sys,subprocess,shutil
here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha018/adapt.py'),str(r)])
root=r/'src/coreclr'
host=root/'pal/tests/libnx/host'
pal=root/'pal/src/map/libnx'
for d in (host,pal):shutil.copyfile(here.parents[1]/'cases19/manifest.h',d/'manifest.h')
shutil.copyfile(here/'suite.h',host/'suite.h')
def once(s,a,b):
    if s.count(a)!=1: raise ValueError((a,s.count(a)))
    return s.replace(a,b)
def patch(path,fn):
    path.write_text(fn(path.read_text()))
def version(s):return s.replace('alpha018','alpha019').replace('Alpha018','Alpha019')
def mapper(s):
    a='static bool alphaKnownRuntime(const void* data,size_t size){'
    s=once(version(s),a,'''#include "manifest.h"
static bool rd19Digest(const void* data,size_t size,unsigned id){
 if(!data||id<1||id>8||size!=rdCases[id-1].size)return false;
 unsigned char digest[32];sha256CalculateHash(digest,data,size);
 char h[65];for(unsigned i=0;i<32;i++)snprintf(h+2*i,3,"%02x",(unsigned)digest[i]);
 return !strcmp(h,rdCases[id-1].hash);
}
static bool rd19Size(size_t n){
 for(const auto& c:rdCases)if(n==c.size)return true;
 return false;
}
static bool rd19Case(const void* data,size_t size){
 for(unsigned id=1;id<=8;id++)if(rd19Digest(data,size,id))return true;
 return false;
}
extern "C" bool Rd19Verify(const void* data,size_t n,unsigned id){
 return data && n && n<=16384 && query(data,n,Perm_R) && rd19Digest(data,n,id);
}
'''+a)
    s=once(s,'bytes!=5167104&&bytes!=4096','bytes!=5167104&&bytes!=4096&&!rd19Size(bytes)')
    return once(s,'||alphaKnownRuntime(all,bytes)','||alphaKnownRuntime(all,bytes)||rd19Case(all,bytes)')
def jit(s):
    a='extern "C" bool Rd18Method(const void*,unsigned);'
    s=once(s,a,'''extern "C" bool Rd18Method(const void*,unsigned,const void*,size_t);
static bool Rd19CheckModule(MethodDesc* method){
    auto* mod=method->GetModule();
    if(mod->IsSystem())return true;
    auto* layout=mod->GetPEAssembly()->GetLoadedLayout();
    return layout && !layout->IsMapped() && Rd18Method(mod,method->GetMemberDef(),layout->GetBase(),layout->GetSize());
}''')
    for gap in ['\n            ',' ']:
        s=once(s,'m_pMethodBeingCompiled->GetModule()->IsSystem() ||'+gap+'Rd18Method(m_pMethodBeingCompiled->GetModule(),m_pMethodBeingCompiled->GetMemberDef())','Rd19CheckModule(m_pMethodBeingCompiled)')
    return s
def main(s):
    s=version(s).replace('CORECLR BLOCKED: general descriptor semantics, GC suspension and JIT not implemented. No managed code executed.','native preflight only; managed tests follow on opt-in.')
    a='        bool attempt=false;'
    s=once(s,a,a+'''
        puts("Left/Right selects a case. Y runs once. + cancels.");
        printf("Selected %s\\n",rdName());''')
    a='            if(down&HidNpadButton_Y){attempt=true;break;}'
    s=once(s,a,'''            if(down&(HidNpadButton_Left|HidNpadButton_Right)){
                rd19.selected=(rd19.selected+((down&HidNpadButton_Left)?7:1))%8;
                printf("Selected %s\\n",rdName());
            }
'''+a)
    a='            const char* keys[]={"APP_PATHS"'
    s=once(s,a,'''            char selectedPath[128],resolver19[32];
            snprintf(selectedPath,sizeof selectedPath,"%s/%s.dll",root,rdName());
            snprintf(resolver19,sizeof resolver19,"%llu",(unsigned long long)reinterpret_cast<uintptr_t>(Rd19Resolver));
            fprintf(waylith,"Alpha019 selected %s\\n",selectedPath);
            if(!alphaSync(waylith))svcExitProcess();
'''+a)
    s=once(s,'"System.Runtime.EnableWriteXorExecute"};','"System.Runtime.EnableWriteXorExecute","PINVOKE_OVERRIDE"};')
    s=once(s,'"true","false","false","true"};','"true","false","false","true",resolver19};')
    s=once(s,'"Waylith Alpha019",7,keys','"Waylith Alpha019",rd19.selected==7?8:7,keys')
    s=once(s,'"/switch/waylith-alpha019-runtime/Probe.dll",&answer','selectedPath,&answer')
    s=once(s,'rd18.success(hr,answer)','rd19.pass(hr,answer)')
    return once(s,'pass?"CoreCLR: managed Probe.Main returned 42 PASS"', 'pass?(rd19.selected?"CoreCLR: selected managed case returned 42 PASS":"CoreCLR: managed Probe.Main returned 42 PASS")')
patch(root/'vm/jitinterface.cpp',jit)
patch(pal/'mapping.cpp',mapper)
patch(host/'bank.h',lambda s:version(s[:s.index('#include "probe.h"')])+(here/'hooks.h').read_text())
patch(host/'main.cpp',main)
patch(host/'branches.h',lambda s:once(s,'slots=256','slots=1024'))
patch(host/'ledger.h',lambda s:once(s,'limit=96','limit=192'))
patch(host/'alpha_journal.h',version)
subprocess.check_call(['git','-C',str(r),'diff','--check'])
