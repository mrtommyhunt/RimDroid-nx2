#include "interop.h"
extern "C" const char* Rd33Image(const void*,size_t,unsigned);
static Mutex rd33Lock{};
static rd33::Scope rd33Scopes[17]{};
extern "C" bool Rd33Begin(const void* stub,const void* mod,const void* base,size_t size,unsigned token,const char* lib,const char* name){
    if(!rd22Game || !rd12::mine() || !rd18.module || !stub || !mod)return false;
    Rd15Gate();
    const char* image=Rd33Image(base,size,token);
    bool allowed=rd33::allowed(image,lib,name);
    fprintf(output,"Alpha033 interop owner=%s token=%08x import=%.96s/%.160s eligible=%d\n",
        image?image:"unverified",token,lib?lib:"?",name?name:"?",int(allowed));
    fflush(output);
    if(!allowed)return false;
    rd12::Rd32Lock lock(&rd33Lock);
    Handle h=threadGetCurHandle();
    for(auto& x:rd33Scopes)if(x.thread==h)return false;
    for(auto& x:rd33Scopes)if(!x.thread){x={h,stub,mod,token};return true;}
    return false;
}
extern "C" bool Rd33Valid(const void* stub,const void* mod){
    Rd15Gate();
    rd12::Rd32Lock lock(&rd33Lock);
    for(auto& x:rd33Scopes)if(x.matches(threadGetCurHandle(),stub,mod))return true;
    return false;
}
extern "C" void Rd33End(const void* stub){
    rd12::Rd32Lock lock(&rd33Lock);
    for(auto& x:rd33Scopes)if(x.thread==threadGetCurHandle()&&x.stub==stub){x={};return;}
    rd12::require(false,"BLOCKED: Alpha033 interop scope mismatch");
}
static int rd33Init(const char*,char* error){
    if(error)error[0]=0;
    WaylithStartupTrace("Alpha033 Steam initialization unavailable: no client");
    return 2;
}
static bool rd33Running(){WaylithStartupTrace("Alpha033 Steam client unavailable");return false;}
static bool rd33Restart(uint32_t){WaylithStartupTrace("Alpha033 Steam client unavailable: no relaunch performed");return false;}
static void rd33Idle(){WaylithStartupTrace("Alpha033 no Steam session");}
extern "C" const void* Rd33Service(const void* base,size_t n,unsigned token,const char* lib,const char* name,const uint8_t* sig,unsigned len){
    if(!rd22Game || !rd12::mine() || !rd18.module || !rd33::steam(lib))return nullptr;
    Rd15Gate();
    const char* image=Rd33Image(base,n,token);
    if(!rd33::allowed(image,lib,name))return nullptr;
    auto api=rd33::classify(name,sig,len);
    fprintf(output,"Alpha033 Steam request %.128s token=%08x handler=%u signature=",name,token,unsigned(api));
    for(unsigned i=0;sig && i<len && i<32;++i)fprintf(output,"%02x",unsigned(sig[i]));
    fprintf(output,"\n");fflush(output);
    switch(api){
        case rd33::Init:return (const void*)rd33Init;
        case rd33::Running:return (const void*)rd33Running;
        case rd33::Restart:return (const void*)rd33Restart;
        case rd33::Shutdown:case rd33::Callbacks:return (const void*)rd33Idle;
        default:return nullptr;
    }
}
