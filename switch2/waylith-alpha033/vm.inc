extern "C" bool Rd33Begin(const void*,const void*,const void*,size_t,unsigned,const char*,const char*);
extern "C" bool Rd33Valid(const void*,const void*);
extern "C" const void* Rd33Service(const void*,size_t,unsigned,const char*,const char*,const uint8_t*,unsigned);
extern "C" bool Rd33EnterVM(PInvokeMethodDesc* owner,MethodDesc* stub){
    auto* mod=owner->GetModule();
    if(!stub || !stub->IsILStub() || !stub->IsDynamicMethod() || stub->IsLCGMethod() ||
        stub->GetMemberDef()!=0x06000000 || stub->GetModule()!=mod || mod->IsSystem() ||
        owner->IsQCall() || owner->IsVarArgs() || !owner->IsStatic() ||
        owner->GetLoaderAllocator()->IsCollectible() || !mod->GetPEAssembly())return false;
    auto* layout=mod->GetPEAssembly()->GetLoadedLayout();
    return layout && !layout->IsMapped() && Rd33Begin(stub,mod,layout->GetBase(),layout->GetSize(),
        owner->GetMemberDef(),owner->GetLibNameRaw(),owner->GetEntrypointName());
}
extern "C" const void* Rd33BindVM(PInvokeMethodDesc* owner){
    auto* mod=owner->GetModule();
    if(mod->IsSystem() || owner->IsQCall() || owner->IsVarArgs() || !owner->IsStatic() ||
       owner->GetLoaderAllocator()->IsCollectible() || !mod->GetPEAssembly())return nullptr;
    auto* layout=mod->GetPEAssembly()->GetLoadedLayout();
    if(!layout || layout->IsMapped())return nullptr;
    PCCOR_SIGNATURE sig=nullptr;
    DWORD len=0;
    owner->GetSig(&sig,&len);
    return Rd33Service(layout->GetBase(),layout->GetSize(),owner->GetMemberDef(),
        owner->GetLibNameRaw(),owner->GetEntrypointName(),sig,len);
}
