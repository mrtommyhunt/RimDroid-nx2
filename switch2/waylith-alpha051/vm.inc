extern "C" void Rd33End(const void*);
extern "C" bool Rd51Begin(const void*,const void*,const void*,size_t,const void*,size_t,uintptr_t,const uint8_t*,unsigned);
struct Rd51Call {
    MethodDesc* active=nullptr;
    Rd51Call(MethodDesc* stub,VASigCookie* cookie,PCODE pc){
        if(!pc || !stub || !stub->IsILStub() || !stub->IsDynamicMethod() || stub->IsLCGMethod() ||
           stub->GetMemberDef()!=0x06000000 || stub->GetLoaderAllocator()->IsCollectible())return;
        auto* owner=cookie->pModule;
        auto* mod=stub->GetModule();
        if(!owner || !mod || owner->IsSystem() || mod->IsSystem() || owner->GetLoaderAllocator()->IsCollectible() ||
           !owner->GetPEAssembly() || !mod->GetPEAssembly())return;
        auto* a=owner->GetPEAssembly()->GetLoadedLayout();
        auto* b=mod->GetPEAssembly()->GetLoadedLayout();
        Signature sig=cookie->signature;
        if(a && b && !a->IsMapped() && !b->IsMapped() &&
           Rd51Begin(stub,mod,a->GetBase(),a->GetSize(),b->GetBase(),b->GetSize(),(uintptr_t)pc,sig.GetRawSig(),sig.GetRawSigLen()))active=stub;
    }
    ~Rd51Call(){if(active)Rd33End(active);}
};
static PCODE Rd51Get(VASigCookie*,MethodDesc*,PCODE);
