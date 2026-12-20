extern "C" void* Rd12Reserve(size_t n){
    using namespace rd12;
    Rd15Gate();
    size_t i=arena.count.load(std::memory_order_acquire);
    unsigned state=phase.load(std::memory_order_acquire);
    fprintf(output,"Alpha034 JIT request heap=%zu/%zu code=%zu branch=%zu phase=%u methods=%zu\n",
        i+1,size_t(Rd34Pool::limit),n,size_t(RdBranches::poolBytes),state,ledger.count);
    fflush(output);
    require(writer.mine(threadGetCurHandle()),"BLOCKED: Alpha034 heap outside writer");
    require(n==Rd34Pool::codeBytes,"BLOCKED: Alpha034 unsupported heap size");
    require(i<Rd34Pool::limit,"BLOCKED: Alpha034 code heap limit");
    if(i==0){
        require(state==0,"BLOCKED: Alpha034 initial heap phase");
        phase.store(1);
        ledger.pool=&arena;
    }else{
        require(state==9,"BLOCKED: Alpha034 heap requested during compilation");
        rd15Reset();
    }
    WaylithStartupTrace("RyuJIT: reserving isolated code heap");
    auto& code=jitHeaps[i];
    const size_t bytes=Rd34Pool::extent;
    Result rc=jitCreate(&code,bytes);
    fprintf(output,"Alpha034 jitCreate heap=%zu bytes=%zu rc=0x%x\n",i+1,bytes,unsigned(rc));
    fflush(output);
    require(R_SUCCEEDED(rc) && code.type==JitType_SetProcessMemoryPermission && code.size==bytes &&
        code.rw_addr && code.rx_addr && code.src_addr && code.rw_addr!=code.src_addr &&
        code.rx_addr!=code.src_addr && code.rw_addr!=code.rx_addr &&
        perm((uintptr_t)code.rx_addr,bytes,Perm_Rx) && perm((uintptr_t)code.rw_addr,bytes,Perm_Rw),
        "BLOCKED: Alpha034 JIT backend or permissions");
    require(arena.install((uintptr_t)code.rx_addr,n),"BLOCKED: Alpha034 heap layout or overlap");
    links.pool=arena.current().islands.base;
    phase.store(2,std::memory_order_release);
    return code.rx_addr;
}
extern "C" bool Rd12Commit(void* p,size_t n){
    using namespace rd12;
    size_t i=arena.index((uintptr_t)p);
    if(i==Rd34Pool::limit)return false;
    require(mine() && writer.mine(threadGetCurHandle()) && arena.heaps[i].span.extend((uintptr_t)p,n),
            "BLOCKED: Alpha034 unexpected heap commit");
    return true;
}
