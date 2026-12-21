extern "C" bool Rd69Begin(const void*,const void*,const void*,size_t,unsigned,const uint8_t*,unsigned);
extern "C" void Rd33End(const void*);
struct Rd69Scope {
    MethodDesc* active=nullptr;
    Rd69Scope(MethodDesc* owner,MethodDesc* stub,PCCOR_SIGNATURE sig,DWORD len){
        if(!owner || !stub || !stub->IsILStub() || !stub->IsDynamicMethod() || stub->IsLCGMethod() ||
           stub->GetMemberDef()!=0x06000000 || owner->IsDynamicMethod() || owner->IsStatic() ||
           owner->IsVarArg() || owner->GetLoaderAllocator()->IsCollectible() ||
           stub->GetLoaderAllocator()->IsCollectible() || strcmp(owner->GetName(),"Invoke"))return;
        auto* mod=owner->GetModule();
        if(!mod || mod!=stub->GetModule() || mod->IsSystem() || !mod->GetPEAssembly())return;
        auto* layout=mod->GetPEAssembly()->GetLoadedLayout();
        if(layout && !layout->IsMapped() && Rd69Begin(stub,mod,layout->GetBase(),layout->GetSize(),
            owner->GetMemberDef(),sig,len))active=stub;
    }
    ~Rd69Scope(){if(active)Rd33End(active);}
};
