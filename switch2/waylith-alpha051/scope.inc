extern "C" const char* Rd51Lookup(uintptr_t);
extern "C" bool Rd51Begin(const void* stub,const void* mod,const void* base,size_t size,const void* other,size_t n,uintptr_t pc,const uint8_t* sig,unsigned len){
    if(!rd22Game || !rd12::mine() || !rd18.module || !stub || !mod)return false;
    Rd15Gate();
    const char* image=Rd33Image(base,size,0x06000001);
    const char* target=Rd33Image(other,n,0x06000001);
    const char* api=Rd51Lookup(pc);
    bool ok=api && target && image && (!strcmp(image,"Waylith.dll") || !strcmp(image,"Brutal.Vulkan.dll") || !strcmp(image,"Brutal.Vulkan.Abstractions.dll")) &&
        (!strcmp(target,image) || !strcmp(target,"com.rlabrecque.steamworks.net.dll")) &&
        sig && len>=3 && len<=512 && (sig[0]==1 || sig[0]==2 || sig[0]==9);
    fprintf(output,"Alpha051 calli owner=%s stub=%s api=%s pc=%p eligible=%d signature=",image?image:"?",target?target:"?",api?api:"?",(void*)pc,int(ok));
    for(unsigned i=0;sig && i<len && i<48;i++)fprintf(output,"%02x",unsigned(sig[i]));
    fprintf(output,"\n");fflush(output);
    if(!ok)return false;
    rd12::Rd32Lock lock(&rd33Lock);
    Handle h=threadGetCurHandle();
    for(auto& x:rd33Scopes)if(x.thread==h)return false;
    // Row one is the catalog identity witness, not the synthetic stub token.
    for(auto& x:rd33Scopes)if(!x.thread){x={h,stub,mod,0x06000001};return true;}
    return false;
}
