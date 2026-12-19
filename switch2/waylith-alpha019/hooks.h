// SPDX-License-Identifier: GPL-3.0-or-later
#include "suite.h"
#include "manifest.h"
#include "probe.h"
static Rd18Probe rd18;
static Rd19Policy rd19;
static const char* rdName(){return rd19.selected?rdCases[rd19.selected-1].name:"Probe";}
extern "C" bool Rd18Verify(const void*,size_t);
extern "C" bool Rd19Verify(const void*,size_t,unsigned);
extern "C" void Rd18Stage(unsigned n){
    Rd15Gate();
    rd12::require(rd18.started && n<=2,"BLOCKED: unexpected assembly execution");
    static const char* stages[]={"Probe: entering LoadAssembly","Probe: setting arguments","Probe: entering ExecuteMainMethod"};
    WaylithStartupTrace(stages[n]);
}
extern "C" void Rd18Loaded(const void* module,const void* base,size_t bytes){
    Rd15Gate();
    bool verified=rd19.selected?Rd19Verify(base,bytes,rd19.selected):Rd18Verify(base,bytes);
    rd12::require(rd18.bind(module,verified),"BLOCKED: selected module hash or RO permissions");
    WaylithStartupTrace("Probe: loaded flat module SHA256 and RO verified");
}
extern "C" bool Rd18Method(const void* module,unsigned token,const void* base,size_t bytes){
    Rd15Gate();
    if(module!=rd18.module){
        rd12::require(rd18.started && rd18.module && rd19.dependency(module,token,Rd19Verify(base,bytes,8)),
                      "BLOCKED: unauthorized dependency");
        WaylithStartupTrace("Helper: exact module and method approved");
        return true;
    }
    rd12::require(rd18.started && module && rd19.accepts(rd19.selected,token),"BLOCKED: case token");
    if(token==(rd19.selected?0x06000001u:0x06000002u))rd19.mainSeen=true;
    fprintf(output,"Verified %s token=0x%08x\n",rdName(),token);
    return true;
}
extern "C" int Rd19Add(int x,int y){
    Rd15Gate();
    rd12::require(rd19.selected==7 && rd19.mainSeen && !rd19.nativeSeen && x==17 && y==25,"BLOCKED: native call contract");
    rd19.nativeSeen=true;
    WaylithStartupTrace("Interop: linked Rd19Add called with 17 and 25");
    return x+y;
}
extern "C" const void* Rd19Resolver(const char* library,const char* entry){
    if(!library || !entry || strcmp(library,"WaylithLocal") || strcmp(entry,"Rd19Add"))return nullptr;
    Rd15Gate();
    rd12::require(rd19.selected==7 && rd18.module,"BLOCKED: local import outside interop case");
    return reinterpret_cast<const void*>(&Rd19Add);
}
