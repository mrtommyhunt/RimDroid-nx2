# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path
import os,sys,subprocess,shutil

def edit(path,a,b):
    s=path.read_text()
    if s.count(a)!=1: raise ValueError((path,a,s.count(a)))
    path.write_text(s.replace(a,b))

here=Path(__file__).resolve().parent
r=Path(sys.argv[1])
subprocess.check_call([sys.executable,str(here.parent/'waylith-alpha058/adapt.py'),str(r)])
core=r/'src/coreclr'
host=core/'pal/tests/libnx/host'
for path in [*host.glob('*.h'),*host.glob('*.cpp'),core/'pal/src/map/libnx/mapping.cpp',r/'src/native/libs/System.Native/pal_io.c']:
    s=path.read_text()
    path.write_text(s.replace('waylith-alpha058','waylith-alpha071').replace('Waylith alpha058','Waylith alpha071').replace('Alpha058 X:','Alpha071 X:'))
bank=host/'bank.h'
edit(bank,'ALPHA 058','ALPHA 068')

shutil.copyfile(here/'font59.h',host/'font59.h')
edit(bank,'#include "interop.h"','#include "interop.h"\n#include "font59.h"')
a='    bool allowed=env49 || free40 || (!shared && rd33::allowed(image,lib,name)) ||'
edit(bank,a,r'''    const bool font59=rd59::allow(image,target36,shared!=nullptr,token,lib,name,sig40,len40);
    if(rd59::eq(lib,"imgui_freetype") || rd59::eq(lib,"imgui")){
        fprintf(output,"Alpha071 UI stub %s/%s token=%08x allowed=%d signature=",lib,name?name:"?",token,int(font59));
        for(unsigned j=0;sig40 && j<len40 && j<40;j++)fprintf(output,"%02x",unsigned(sig40[j]));
        fprintf(output," owner=%s stub=%s shared=%d bytes=%u\n",image?image:"?",target36?target36:"?",int(shared!=nullptr),unsigned(len40));fflush(output);
    }
    bool allowed=font59 || env49 || free40 || (!shared && rd33::allowed(image,lib,name)) ||''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])

# Log the VM call boundary, not a speculative successful JIT return.
mt=core/'vm/methodtable.cpp'
guard='#if defined(TARGET_LIBNX) && defined(TARGET_ARM64) && !defined(DACCESS_COMPILE)\n'
def gated(s):
    return '\n'+guard+s+'\n#endif\n'
a='#include "common.h"'
edit(mt,a,a+gated('extern "C" void Rd62Ctor(unsigned,const char*);'))
src=mt.read_text()
start=src.index('BOOL MethodTable::RunClassInitEx(')
end=src.index('\n}',start)
part=src[start:end]
def insert(marker,code):
    global part
    assert part.count(marker)==1,marker
    part=part.replace(marker,gated(code)+marker)
insert('    BOOL fRet = FALSE;', '''    auto* pe62=GetModule()->GetPEAssembly();
    const char* name62=pe62 ? pe62->GetSimpleName() : nullptr;
    const unsigned id62=(name62 && !strcmp(name62,"UnityStubs")) ? GetCl() : 0;''')
insert('        if (pCanonMT->IsSharedByGenericInstantiations())','    if(id62) Rd62Ctor(id62,"before call");')
insert('        fRet = TRUE;','    if(id62) Rd62Ctor(id62,"returned");')
insert('        // Exception set by parent','    if(id62) Rd62Ctor(id62,"exception");')
mt.write_text(src[:start]+part+src[end:])
a='extern "C" void Rd35Compile(const char* assembly,const char* method,unsigned token){'
edit(bank,a,r'''extern "C" void Rd62Ctor(unsigned id,const char* phase){
    char line[144];
    snprintf(line,sizeof line,"Alpha071 UnityStubs TypeDef=%08x thread=%x .cctor %s",id,unsigned(threadGetCurHandle()),phase);
    WaylithStartupTrace(line);
}
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])

# Observe metadata resolution without modifying managed IL or calling managed code.
jit=core/'vm/jitinterface.cpp'
a='extern "C" void Rd41Reference(const char*,const char*,const char*,const char*);'
edit(jit,a+ '\n',a+'''
extern "C" void Rd63Ref(unsigned,const char*,const char*,const char*,const char*,unsigned);
''')
a='    if(callerHandle && pMD){\n        MethodDesc* source41=GetMethod(callerHandle);'
edit(jit,a+'''
''',a+'''
        if(source41 && !source41->IsDynamicMethod() && !pMD->IsDynamicMethod()){
            unsigned t63=source41->GetMemberDef();
            if(t63==0x0600003e || t63==0x060001e0 || t63==0x060001e2 || t63==0x06001742 || t63==0x06003e30 || t63==0x0600003f || t63==0x06000f02 || t63==0x0600173f || t63==0x06001741){
                auto* pe63=source41->GetModule()->GetPEAssembly();
                auto* mod63=pe63 ? pe63->GetSimpleName() : nullptr;
                if(mod63 && !strcmp(mod63,t63==0x06003e30 ? "System.Private.CoreLib" : (t63==0x0600003e || t63==0x0600003f) ? "RimWorld":"UnityStubs")){
                    LPCUTF8 ns63=nullptr;
                    auto* owner63=source41->GetMethodTable()->GetFullyQualifiedNameInfo(&ns63);
                    auto* target63=pMD->GetMethodTable()->GetFullyQualifiedNameInfo(&ns63);
                    Rd63Ref(t63,owner63,source41->GetName(),target63,pMD->GetName(),pMD->GetMemberDef());
                }
            }
        }
''')
with bank.open('a') as out:
    out.write(r'''
extern "C" void Rd63Ref(unsigned tok,const char* owner,const char* name,const char* target,const char* method,unsigned dest){
    static std::atomic<unsigned> count63{0};
    static std::atomic<unsigned> discovery71{0};
    if((tok==0x0600198e || tok==0x06003831 ? discovery71 : count63).fetch_add(1)>=128)return;
    char line[400];
    snprintf(line,sizeof line,"Alpha071 JIT reference only thread=%x %08x %.72s::%.72s -> %.72s::%.72s %08x",
        unsigned(threadGetCurHandle()),tok,owner?owner:"?",name?name:"?",target?target:"?",method?method:"?",dest);
    WaylithStartupTrace(line);
}
''')
a='    publish(arena.current().span,(uintptr_t)p,data,n);'
edit(bank,a,a+'''
    if(ledger.count>=3600 && ledger.count<3800){
        char rx63[160];
        snprintf(rx63,sizeof rx63,"Alpha071 published span thread=%x start=%p bytes=%zu",
            unsigned(threadGetCurHandle()),(void*)(uintptr_t)p,size_t(n));
        WaylithStartupTrace(rx63);
    }''')
trace=host/'trace.cpp'
s=trace.read_text()
start=s.index('extern "C" void __wrap_PAL_LibnxBeginException(LibnxExceptionState* state)')
pos=s.index('{',start)+1
assert ';' not in s[start:pos]
trace.write_text(s[:pos]+'\n    LibnxRuntimeDiagnostic("Alpha071 PAL native exception entry");\n'+s[pos:])
subprocess.check_call(['git','-C',str(r),'diff','--check'])

# Keep IL and exception regions intact. Request the existing CoreCLR MinOpts path
# only for the catalog-verified UnityStubs.AssetRegistry registration method.
a='static CORJIT_FLAGS GetCompileFlags(PrepareCodeConfig* prepareConfig, MethodDesc* ftn, CORINFO_METHOD_INFO* methodInfo)'
edit(jit,a,gated('extern "C" void Rd64Policy(unsigned);')+a)
a='    // Set optimization flags\n    if (!flags.IsSet(CORJIT_FLAGS::CORJIT_FLAG_MIN_OPT))'
edit(jit,a,gated(r'''    if (!ftn->IsNoMetadata() && !ftn->IsDynamicMethod() && ftn->GetMemberDef()==0x060001e0 &&
        ftn->GetMethodTable()->GetCl()==0x0200004d) {
        auto* pe64=ftn->GetModule()->GetPEAssembly();
        auto* module64=pe64 ? pe64->GetSimpleName() : nullptr;
        LPCUTF8 ns64=nullptr;
        auto* type64=ftn->GetMethodTable()->GetFullyQualifiedNameInfo(&ns64);
        if (module64 && !strcmp(module64,"UnityStubs") && type64 && !strcmp(type64,"AssetRegistry") &&
            !strcmp(ftn->GetName(),"Register")) {
            bool old64=flags.IsSet(CORJIT_FLAGS::CORJIT_FLAG_MIN_OPT);
            flags.Set(CORJIT_FLAGS::CORJIT_FLAG_MIN_OPT);
            Rd64Policy(old64 ? 1u : 0u);
        }
    }''')+a)
# Count short weak-handle events without file I/O, locks, or object capture in GC helpers.
marshal=core/'vm/marshalnative.cpp'
a='extern "C" OBJECTHANDLE QCALLTYPE GCHandle_InternalAllocWithGCTransition(QCall::ObjectHandleOnStack obj, int type)'
edit(marshal,a,gated('extern "C" void Rd64Weak(unsigned);')+a)
a='    hnd = GetAppDomain()->CreateTypedHandle(obj.Get(), static_cast<HandleType>(type));'
edit(marshal,a,gated('    if(type==HNDTYPE_WEAK_SHORT) Rd64Weak(2);')+a+gated('    if(type==HNDTYPE_WEAK_SHORT) Rd64Weak(hnd ? 3 : 4);'))
a='    return GetAppDomain()->GetHandleStore()->CreateHandleOfType(obj, static_cast<HandleType>(type));'
edit(marshal,a,gated('''    if(type==HNDTYPE_WEAK_SHORT){
        Rd64Weak(0);
        auto h64=GetAppDomain()->GetHandleStore()->CreateHandleOfType(obj, static_cast<HandleType>(type));
        Rd64Weak(h64 ? 1 : 4);
        return h64;
    }''')+a)
a='extern "C" void Rd62Ctor(unsigned id,const char* phase){'
edit(bank,a,r'''static_assert(ATOMIC_INT_LOCK_FREE==2,"Alpha071 requires lock-free counters");
static std::atomic<unsigned> rd64Count[5]{};
static std::atomic<unsigned> rd64Left{0};
extern "C" void Rd64Weak(unsigned i){
    if(i<5) rd64Count[i].fetch_add(1,std::memory_order_relaxed);
}
static void rd64Snapshot(const char* why){
    char line[200];
    snprintf(line,sizeof line,"Alpha071 %.35s global weak short fast=%u/%u slow=%u/%u null=%u (attempt/success)",
        why,rd64Count[0].load(),rd64Count[1].load(),rd64Count[2].load(),rd64Count[3].load(),rd64Count[4].load());
    WaylithStartupTrace(line);
}
extern "C" void Rd64Policy(unsigned old){
    WaylithStartupTrace(old?"Alpha071 AssetRegistry.Register MinOpts already active":"Alpha071 AssetRegistry.Register requesting MinOpts");
    rd64Snapshot("Register compilation");
    rd64Left.store(24);
}
'''+a+'''
    if(id==0x0200004d)rd64Snapshot(phase);''')
a='extern "C" void Rd35Compile(const char* assembly,const char* method,unsigned token){'
edit(bank,a,a+'''
    unsigned left64=rd64Left.load();
    if(left64 && rd64Left.compare_exchange_strong(left64,left64-1))rd64Snapshot("JIT checkpoint");''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])

# Only alter optimization flags, never rewrite a lock, finally block, or GC operation.
shutil.copyfile(here/'policy65.h',core/'vm/policy65.h')
a='extern "C" void Rd64Policy(unsigned);'
edit(jit,a,a+'''
#include "policy65.h"
extern "C" void Rd65Policy(unsigned,unsigned);''')
a='    // Set optimization flags\n    if (!flags.IsSet(CORJIT_FLAGS::CORJIT_FLAG_MIN_OPT))'
edit(jit,a,gated(r'''    if (!ftn->IsNoMetadata() && !ftn->IsDynamicMethod()) {
        unsigned tok65=ftn->GetMemberDef();
        const char* expected65=rd65::module(tok65);
        if (expected65) {
            auto* pe65=ftn->GetModule()->GetPEAssembly();
            const char* mod65=pe65 ? pe65->GetSimpleName() : nullptr;
            if (mod65 && !strcmp(mod65,expected65)) {
                LPCUTF8 ns65=nullptr;
                auto* type65=ftn->GetMethodTable()->GetFullyQualifiedNameInfo(&ns65);
                if (rd65::match(tok65,mod65,type65,ftn->GetName())) {
                    bool old65=flags.IsSet(CORJIT_FLAGS::CORJIT_FLAG_MIN_OPT);
                    flags.Set(CORJIT_FLAGS::CORJIT_FLAG_MIN_OPT);
                    Rd65Policy(tok65,old65 ? 1u : 0u);
                }
            }
        }
    }''')+a)
a='extern "C" void Rd64Policy(unsigned old){'
edit(bank,a,r'''extern "C" void Rd65Policy(unsigned tok,unsigned old){
    char line[160];
    snprintf(line,sizeof line,"Alpha071 targeted MinOpts token=%08x previous=%u thread=%x",tok,old,unsigned(threadGetCurHandle()));
    WaylithStartupTrace(line);
    rd64Snapshot("target compile flags");
}
'''+a)
subprocess.check_call(['git','-C',str(r),'diff','--check'])

# Match the existing silent initialization policy, leaving on-disk assemblies intact.
shutil.copyfile(here/'policy66.h',core/'vm/policy66.h')
a='static TADDR UnsafeJitFunctionWorker('
edit(jit,a,gated((here/'vm66.inc').read_text())+a)
a='    Rd52Scope scope52(methodInfo,ftn);'
edit(jit,a,a+'\n    Rd66Scope mixer66(methodInfo,ftn);')
a='static std::atomic<bool> rd48Pending{false};'
edit(bank,a,r'''static std::atomic<bool> rd66Silent{false},rd66Compare{false};
extern "C" bool Rd66Silent(){return rd66Silent.load();}
extern "C" bool Rd66Compare(){return rd66Compare.load();}
extern "C" void Rd66Event(unsigned use,const uint8_t* sig,unsigned len,unsigned size,unsigned eh){
    char hex[81]={},line[280];
    for(unsigned i=0;sig && i<len && i<40;i++)snprintf(hex+2*i,3,"%02x",unsigned(sig[i]));
    snprintf(line,sizeof line,"Alpha071 mixer registration compile policy=%s silent=%u comparison=%u signature=%s size=%u eh=%u",
        use?"skip audio groups":"original",unsigned(Rd66Silent()),unsigned(Rd66Compare()),hex,size,eh);
    WaylithStartupTrace(line);
}
'''+a)
a='    rd48Pending.store(silent!=0);'
edit(bank,a,'    rd66Silent.store(silent && sig && len==3 && sig[0]==0x20 && sig[1]==0 && sig[2]==1);\n'+a)
a='                rd45Alternate=(padGetButtons(&pad)&HidNpadButton_R)!=0;'
edit(host/'main.cpp',a,a+'''
                rd66Compare.store((padGetButtons(&pad)&HidNpadButton_ZL)!=0);
                WaylithStartupTrace(Rd66Compare()?"Alpha071 original mixer comparison":"Alpha071 silent mixer trial");''')
a='    rd38Progress(assembly,method);'
edit(bank,a,a+r'''
    if(assembly && method && (!strcmp(method,"MainMenuOnGUI") || !strcmp(method,"RegisterAudioMixerGroup") ||
       !strcmp(method,"SetFloat") || !strcmp(method,"FindMatchingGroups") || !strcmp(method,"CreateGroup") ||
       !strcmp(method,"AddGroup") || !strcmp(method,"OnGUI"))){
        char checkpoint66[220];
        snprintf(checkpoint66,sizeof checkpoint66,"Alpha071 compilation only %.70s::%.70s %08x",assembly,method,token);
        WaylithStartupTrace(checkpoint66);
    }''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])

main=host/'main.cpp'
shutil.copyfile(here/'paths68.h',host/'paths68.h')
main.write_text('#include "paths68.h"\n'+main.read_text())
a='            if(rd22Game && (chdir(staged) ||'
edit(main,a,r'''            if(rd22Game){
                if(!rd68Folders(staged)){
                    fprintf(waylith,"Alpha071 writable directory preflight failed errno=%d\n",errno);
                    alphaSync(waylith);output=nullptr;alphaEnd(waylith,"Storage unavailable");return 1;
                }
                fprintf(waylith,"Alpha071 writable Saves Config ShaderCache PASS; named invariant cultures enabled\n");
                alphaSync(waylith);
            }
'''+a)
src=main.read_text()
count68='(rd22Game||rd19.selected>=7)?8:7'
assert src.count(count68)==1
end=src.index(count68)
start=src.rindex('const char* keys[]=',0,end)
block=src[start:end]
assert block.count('"PINVOKE_OVERRIDE"};')==1 and block.count(',resolver19};')==1,block[-1000:]
block=block.replace('"PINVOKE_OVERRIDE"};', '"System.Globalization.PredefinedCulturesOnly","PINVOKE_OVERRIDE"};').replace(',resolver19};',',rd22Game?"false":"true",resolver19};')
src=src[:start]+block+src[end:].replace(count68,'(rd22Game||rd19.selected>=7)?9:8',1)
a='const int hr=coreclr_execute_assembly(host,domain,0,nullptr,'
pos=src.index(a,start)
assert 'selectedPath' in src[pos:pos+200],src[pos:pos+200]
main.write_text(src[:pos]+r'''const char* args68[]={"-savedatafolder=/switch/waylith-alpha030-game/UserData",nullptr};
                if(rd22Game)WaylithStartupTrace("Alpha071 requesting save root /switch/waylith-alpha030-game/UserData");
                const int hr=coreclr_execute_assembly(host,domain,rd22Game?1:0,rd22Game?args68:nullptr,'''+src[pos+len(a):])
a='    rd38Progress(assembly,method);'
edit(bank,a,a+r'''
    if(method && assembly && (!strcmp(method,"EnsureEnglish") || !strcmp(method,"get_SaveDataFolderPath") ||
        !strcmp(method,"GetAutostartSaveFile") || !strcmp(method,"LoadAllActiveMods") ||
        (!strcmp(method,"Start") && !strcmp(assembly,"Assembly-CSharp")))){
        char text68[180];
        snprintf(text68,sizeof text68,"Alpha071 compilation only %.65s::%.65s token=%08x",assembly,method,token);
        WaylithStartupTrace(text68);
    }''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])

delegate=core/'vm/comdelegate.cpp'
a='extern "C" PCODE QCALLTYPE Delegate_GetMulticastInvokeSlow(MethodTable* pDelegateMT)'
edit(delegate,a,gated((here/'vm69.inc').read_text())+a)
a='        pStub = JitILStub(pStubMD);\n\n        InterlockedCompareExchangeT<PCODE>(&delegateEEClass->m_pMultiCastInvokeStub'
edit(delegate,a,guard+'''        {
            Rd69Scope scope69(pMD,pStubMD,pSig,cbSig);
            pStub = JitILStub(pStubMD);
        }
#else
        pStub = JitILStub(pStubMD);
#endif

        InterlockedCompareExchangeT<PCODE>(&delegateEEClass->m_pMultiCastInvokeStub''')
shutil.copyfile(here/'delegate69.h',host/'delegate69.h')
with bank.open('a') as out:out.write((here/'host69.inc').read_text())
subprocess.check_call(['git','-C',str(r),'diff','--check'])

# Keep worker and per-thread interop accounting in sync.
shutil.copyfile(here/'workers70.h',host/'workers.h')
edit(bank,'rd33Scopes[17]','rd33Scopes[Rd32Workers::capacity+1]')
edit(bank,'''        require(accepting && active && rd22Game && rd18.started && rd18.module && workers.add(h),
            "BLOCKED: Alpha032 worker window, capacity or duplicate");''','''        require(accepting && active && rd22Game && rd18.started && rd18.module,"BLOCKED: Alpha071 worker window closed");
        require(!workers.has(h),"BLOCKED: Alpha071 duplicate worker");
        require(workers.count()<Rd32Workers::capacity,"BLOCKED: Alpha071 worker capacity");
        require(workers.add(h),"BLOCKED: Alpha071 worker admission");''')
edit(main,'if(rd22Game && (chdir(staged) ||','if(rd22Game && (setenv("DOTNET_PROCESSOR_COUNT","2",1) || chdir(staged) ||')
edit(main,'Alpha071 writable Saves Config ShaderCache PASS','Alpha071 workers=32 CPU request=2 writable Saves Config ShaderCache PASS')
subprocess.check_call(['git','-C',str(r),'diff','--check'])


shutil.copyfile(here/'discovery71.h',host/'discovery71.h')
main.write_text('#include "discovery71.h"\n'+main.read_text())
edit(main,'if(!rd68Folders(staged)){','rd71Scan(staged,waylith); alphaSync(waylith);\n                if(!rd68Folders(staged)){')
io=r/'src/native/libs/System.Native/pal_io.c'
a='int32_t SystemNative_ReadDir(DIR* dir, DirectoryEntry* outputEntry)'
edit(io,a,'''extern void Rd71Open(void*,const char*,int);
extern int Rd71Entry(void*,const char*,int);
extern void Rd71Close(void*);
'''+a)
edit(io,'    ConvertDirent(entry, outputEntry);','''    ConvertDirent(entry, outputEntry);
    int saved71 = errno;
    outputEntry->InodeType = Rd71Entry(dir, entry->d_name, outputEntry->InodeType);
    errno = saved71;''')
a='while ((result = opendir(path)) == NULL && errno == EINTR);'
edit(io,a,a+'''
    int saved71 = errno;
    Rd71Open(result,path,result ? 0 : saved71);
    errno = saved71;''')
edit(io,'result = closedir(dir);','Rd71Close(dir);\n    result = closedir(dir);')
with bank.open('a') as out:out.write((here/'dirs71.inc').read_text())
a='static TADDR UnsafeJitFunctionWorker('
edit(jit,a,gated((here/'prof71.inc').read_text())+a)
a='    Rd66Scope mixer66(methodInfo,ftn);'
edit(jit,a,a+'\n    Rd71Scope profiler71(methodInfo,ftn);')
edit(jit,'if(t63==0x0600003e ||','if(t63==0x0600198e || t63==0x06003831 || t63==0x0600003e ||')
edit(jit,'!strcmp(mod63,t63==0x06003e30','!strcmp(mod63,(t63==0x0600198e || t63==0x06003831) ? "Assembly-CSharp" : t63==0x06003e30')
