// Included in mapping.cpp after the private PAL range helpers.
extern "C" void Rd31Gate();
extern "C" void* Rd31Reserve(){
    Rd31Gate();
    void* base=nullptr;
    const char* reason="BLOCKED: Alpha031 stub reservation";
    {
        Lock lock;
        if(rd31Owned.count>=rd31::limit)reason="BLOCKED: Alpha031 stub limit";
        else if(rd31Owned.pending)reason="BLOCKED: Alpha031 nested stub";
        else if(auto* r=reserve(2*P)){
            if(!rd31Owned.begin(r->base))poison();
            base=r->base;
        }
    }
    if(!base && WaylithStartupTrace)WaylithStartupTrace(reason);
    return base;
}
extern "C" void Rd31Cancel(void* base){
    Lock lock;
    auto* r=exact(base,2*P);
    if(!r || r->backing || !rd31Owned.finish(base,false))poison();
    release(*r);
}
extern "C" bool Rd31Publish(void* base,const void* source,size_t header,size_t code,size_t bytes){
    Rd31Gate();
    static_assert(P==rd31::page,"stub layout");
    if(!base||!source||!rd31::valid(header,code,bytes))return false;
    auto* image=static_cast<uint8_t*>(calloc(1,2*P));
    if(!image)return false;
    memcpy(image+P-header,source,header+bytes);
    bool ok=false;
    unsigned rc=0;
    size_t count=0;
    {
        Lock lock;
        auto* r=exact(base,2*P);
        if(!r || r->backing || rd31Owned.pending!=base)poison();
        const KaihenJitImageRange ranges[]={{0,P,Perm_Rw,0},{P,P,Perm_Rx,0}};
        rdMapResult=0;
        if(commit(*r,image,ranges,2,MapNone,true)){
            auto* entry=static_cast<uint8_t*>(base)+P;
            armICacheInvalidate(entry,P);
            if(!query(base,P,Perm_Rw)||!query(entry,P,Perm_Rx)||memcmp(base,image,2*P))poison();
            if(!rd31Owned.finish(base,true))poison();
            ok=true;
        }
        count=rd31Owned.count;
        rc=rdMapResult;
    }
    free(image);
    char msg[200];
    snprintf(msg,sizeof msg,"Alpha031 StubLinker %s count=%zu/%zu entry=%p code=%zu total=%zu map=0x%x",
        ok?"verified RW header and RX code":"commit failed",count,rd31::limit,
        static_cast<uint8_t*>(base)+P,code,bytes,rc);
    if(WaylithStartupTrace)WaylithStartupTrace(msg);
    return ok;
}
