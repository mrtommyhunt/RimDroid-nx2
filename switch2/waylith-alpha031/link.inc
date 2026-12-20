extern "C" void* Rd31Reserve();
extern "C" bool Rd31Publish(void*,const void*,size_t,size_t,size_t);
extern "C" void Rd31Cancel(void*);
extern "C" void Rd31Kind(const char*);
struct Rd31Reservation {
    void* base;
    ~Rd31Reservation(){if(base)Rd31Cancel(base);}
};

Stub* StubLinker::Rd31Link(LoaderHeap* pHeap,DWORD flags,const char* stubType)
{
    STANDARD_VM_CONTRACT;
    Rd31Kind(stubType);
    int globalsize=0;
    int totalSize=CalculateSize(&globalsize);
    if(!pHeap || !pHeap->IsExecutable() || m_fDataOnly ||
       (flags!=NEWSTUB_FL_NONE && flags!=NEWSTUB_FL_INSTANTIATING_METHOD) ||
       (flags==NEWSTUB_FL_INSTANTIATING_METHOD && !m_pTargetMethod) ||
       !rd31::valid(sizeof(Stub),globalsize,totalSize))abort();

    alignas(16) BYTE scratch[rd31::page+64]={};
    Stub* pStubRW=reinterpret_cast<Stub*>(scratch);
    pStubRW->SetupStub(totalSize,flags|NEWSTUB_FL_LOADERHEAP);
    Rd31Reservation reservation{Rd31Reserve()};
    if(!reservation.base)abort();
    BYTE* pCode=static_cast<BYTE*>(reservation.base)+rd31::page;
    if((BYTE*)pStubRW->GetBlob()!=scratch+sizeof(Stub))abort();
    // Use the pinned runtime's actual emitter with final PC and private scratch.
@EMITTER@
    if(!Rd31Publish(reservation.base,scratch,sizeof(Stub),globalsize,totalSize)){
        Rd31Cancel(reservation.base);
        reservation.base=nullptr;
        abort();
    }
    reservation.base=nullptr;
    Stub* result=reinterpret_cast<Stub*>(pCode-sizeof(Stub));
    if((BYTE*)result->GetBlob()!=pCode || result->GetNumCodeBytes()!=(UINT)totalSize)abort();
    return result;
}
