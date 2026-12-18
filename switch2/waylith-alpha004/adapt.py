#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Guarded startup probe. Do not enable RyuJIT publication in this build."""
from pathlib import Path
import sys, subprocess, shutil
r=Path(sys.argv[1]); here=Path(__file__).resolve().parent
assert subprocess.check_output(["git","-C",str(r),"rev-parse","HEAD"],text=True).strip()=="4a1e59e06fba330166a070eab784cc37a3232f6a"
subprocess.check_call([sys.executable,str(here.parent/"waylith-alpha003/adapt.py"),str(r)])
def once(s,old,new):
    assert s.count(old)==1,old
    return s.replace(old,new)
p=r/"src/coreclr/pal/tests/libnx/host/main.cpp"
s=p.read_text()
a='extern "C" void PAL_TerminateEx(int);'
s=once(s,a,a+'''
extern "C" void WaylithStartupTrace(const char* stage){
    if(output && !alphaStage(output,stage)) svcExitProcess();
}
''')
s=once(s,'awaiting user opt-in for actual PAL_InitializeCoreCLR','awaiting user opt-in for guarded coreclr_initialize')
s=once(s,'Alpha003 full runtime: Y attempts actual PAL initialization; + exits. No game or managed execution.',
       'Alpha004: Y attempts guarded CoreCLR initialization; + exits. No game execution.')
start=s.index('        if(attempt && alphaStage(waylith,"entering actual PAL_InitializeCoreCLR;')
end=s.index('\n    }\n    alphaEnd(waylith, code?',start)
s=s[:start]+'''        if(attempt && alphaStage(waylith,"entering guarded coreclr_initialize; dynamic code blocked")){
            output=waylith;
            // coreclr_initialize initializes PAL internally, exactly once.
            // Use only the previously hash-verified CoreLib snapshot path.
            const char* root="/switch/waylith-alpha002-runtime";
            const char* keys[]={"APP_PATHS","TRUSTED_PLATFORM_ASSEMBLIES",
                "APP_CONTEXT_BASE_DIRECTORY","System.Globalization.Invariant",
                "System.GC.Concurrent","System.GC.Server","System.Runtime.EnableWriteXorExecute"};
            const char* values[]={root,"/switch/waylith-alpha002-runtime/System.Private.CoreLib.dll",
                "/switch/waylith-alpha002-runtime/","true","false","false","true"};
            if(setenv("DOTNET_EnableDiagnostics","0",1) ||
               setenv("DOTNET_EnableDiagnostics_Debugger","0",1) ||
               setenv("DOTNET_TieredCompilation","0",1) ||
               setenv("DOTNET_ReadyToRun","0",1) ||
               setenv("DOTNET_gcConcurrent","0",1) ||
               setenv("DOTNET_gcServer","0",1)){
                output=nullptr;alphaEnd(waylith,"startup configuration failed");return 1;
            }
            coreclr_set_error_writer(error_writer);
            void* host=nullptr;unsigned domain=0;
            const int result=coreclr_initialize(argv[0],"Waylith Alpha004",7,keys,values,&host,&domain);
            fprintf(waylith,"Actual coreclr_initialize HRESULT=0x%08x host=%p domain=%u\\n",(unsigned)result,host,domain);
            if(!alphaSync(waylith))svcExitProcess();
            if(result>=0 && host){
                if(!alphaStage(waylith,"CoreCLR initialized; managed invocation blocked by static code guard"))svcExitProcess();
                // No managed invoke until dynamic publication and GC invariants are audited.
                int latched=0;
                if(!alphaStage(waylith,"coreclr_shutdown_2"))svcExitProcess();
                const int shut=coreclr_shutdown_2(host,domain,&latched);
                fprintf(waylith,"coreclr_shutdown_2 HRESULT=0x%08x exit=%d\\n",(unsigned)shut,latched);
                output=nullptr;alphaEnd(waylith,shut<0?"shutdown error; no managed invocation":"CoreCLR initialized; no managed invocation");
                return shut<0?1:0;
            }
            output=nullptr;alphaEnd(waylith,"CoreCLR init failed; no managed invocation");
            return 1;
        }'''+s[end:]
s=once(s,'Waylith v0.0.9 linked CoreCLR preflight','Waylith alpha004 linked CoreCLR preflight')
s=once(s,'if (output) fprintf(output, "NATIVE: %s\\n", text);','if (output) { fprintf(output, "NATIVE: %s\\n", text); fflush(output); }')
s=once(s,'static void error_writer(const char* text) { fprintf(output, "CORECLR: %s\\n", text); }','static void error_writer(const char* text) { if(output){fprintf(output, "CORECLR: %s\\n", text);fflush(output);} }')
p.write_text(s)
p=p.parent/"alpha_journal.h"
s=p.read_text()
p.write_text(once(s,"Boot: Waylith alpha003 timestamp=","Boot: Waylith alpha004 timestamp="))
# Explicit fail-closed guard in allocator, including its single-map fallback.
decl='extern "C" void WaylithStartupTrace(const char*) __attribute__((weak));\n'
p=r/"src/coreclr/utilcode/executableallocator.cpp"
s=p.read_text()
s=once(s,'#include <configuration.h>', '#include <configuration.h>\n#include <stdlib.h>\n'+decl+'''
static void WaylithStopExecutable(const char* stage)
{
    if (WaylithStartupTrace) WaylithStartupTrace(stage);
    abort(); // never give an unaudited writer a pointer
}
''')
for sig,guard in [
    ("void* ExecutableAllocator::Commit(void* pStart, size_t size, bool isExecutable)",'if (isExecutable) WaylithStopExecutable("BLOCKED: ExecutableAllocator::Commit executable");'),
    ("void* ExecutableAllocator::MapRW(void* pRX, size_t size, CacheableMapping cacheMapping)",'WaylithStopExecutable("BLOCKED: ExecutableAllocator::MapRW");'),
    ("void* ExecutableAllocator::AllocateThunksFromTemplate(void *pTemplate, size_t templateSize, void (*dataPageGenerator)(uint8_t* pageBase, size_t size))",'WaylithStopExecutable("BLOCKED: ExecutableAllocator::AllocateThunksFromTemplate");'),
    ("void* ExecutableAllocator::CreateTemplate(void* templateInImage, size_t templateSize, void (*codePageGenerator)(uint8_t* pageBase, uint8_t* pageBaseRX, size_t size))",'WaylithStopExecutable("BLOCKED: ExecutableAllocator::CreateTemplate");')]:
    s=once(s,sig+'\n{',sig+'\n{\n    '+guard)
p.write_text(s)
# Startup checkpoints before each original operation. Do not change their return values.
for path,include,anchors in [
    ("src/coreclr/dlls/mscoree/exports.cpp",'#include "stdafx.h"',[
       ("    ConvertConfigPropertiesToUnicode(","host property conversion"),
       ("    DWORD error = PAL_InitializeCoreCLR(exePath, g_coreclr_embedded);","host PAL initialization"),
       ("    hr = CorHost2::CreateObject(IID_ICLRRuntimeHost4, (void**)&host);","host CreateObject"),
       ("    hr = host->Start();","host Start / EEStartup"),
       ("    hr = host->CreateAppDomainWithManager(","host CreateAppDomainWithManager")]),
    ("src/coreclr/vm/ceemain.cpp",'#include "common.h"',[
       ("        IfFailGo(ExecutableAllocator::StaticInitialize(FatalErrorHandler));","EE executable allocator"),
       ("        Thread::StaticInitialize();","EE thread infrastructure"),
       ("        InitThreadManager();","EE thread manager"),
       ("        StubPrecode::StaticInitialize();","EE stub precode"),
       ("        SystemDomain::Attach();","EE SystemDomain attach"),
       ("        InitializeGarbageCollector();","EE GC initialization"),
       ("        JitHost::Init();","EE JIT host"),
       ("        InitJITAllocationHelpers();","EE JIT allocation helpers"),
       ("        InitJITWriteBarrierHelpers();","EE JIT write barrier helpers"),
       ("        hr = g_pGCHeap->Initialize();","EE GC heap initialize"),
       ("        InitializeExceptionHandling();","EE exception handling"),
       ("        SetGarbageCollectorFullyInitialized();","EE GC fully initialized"),
       ("        SystemDomain::System()->DefaultDomain()->LoadSystemAssemblies();","EE load system assemblies"),
       ("        InitializeThreadStaticData();","EE thread static data")])]:
    p=r/path;s=p.read_text();s=once(s,include,include+'\n'+decl)
    for old,label in anchors:
        indent=old[:len(old)-len(old.lstrip())]
        s=once(s,old,indent+'if (WaylithStartupTrace) WaylithStartupTrace("'+label+'");\n'+old)
    p.write_text(s)
# Compile the same original integer-returning fixture against the target CoreLib.
shutil.copyfile(here/"fixture/Answer.cs",r/"src/coreclr/pal/tests/libnx/host/Probe.cs")
subprocess.check_call(["git","-C",str(r),"diff","--check"])
