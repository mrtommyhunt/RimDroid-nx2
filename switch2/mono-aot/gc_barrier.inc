// SPDX-License-Identifier: GPL-3.0-or-later
// Only a dedicated process-lifetime helper allocation, registered by the
// pinned Mono barrier routine under its existing mutex, may use real SVC
// protection transitions. No generic outside-heap exception.
static void *rd_barrier_page;
static size_t rd_barrier_length;
static u32 rd_barrier_perm;
static void rd_barrier_log(const char *stage, void *addr, size_t len, int flags, void *caller)
{
    char line[256];
    snprintf(line,sizeof(line),"%s caller=%p addr=%p len=%zu flags=0x%x",
        stage,caller,addr,len,flags);
    rd_nx_stage(line);
}
static int rd_barrier_query(void *addr,size_t len,u32 expected)
{
    MemoryInfo info={0}; u32 page=0;
    Result rc=svcQueryMemory(&info,&page,(u64)(uintptr_t)addr);
    char line[320];
    snprintf(line,sizeof(line),"GC barrier query rc=0x%x type=0x%x perm=0x%x attr=0x%x base=0x%llx size=0x%llx expected=0x%x",
        (unsigned)rc,info.type,info.perm,info.attr,(unsigned long long)info.addr,(unsigned long long)info.size,expected);
    rd_nx_stage(line);
    uintptr_t start=(uintptr_t)addr;
    return R_SUCCEEDED(rc) && info.type==MemType_Heap && info.perm==expected &&
        info.attr==0 && !info.ipc_refcount && !info.device_refcount &&
        start>=info.addr && len<=info.size && start-info.addr<=info.size-len;
}
void rd_nx_gc_barrier_register(void *addr,size_t len)
{
    rd_barrier_log("GC helper allocation registration",addr,len,MONO_MMAP_READ|MONO_MMAP_WRITE,__builtin_return_address(0));
    uintptr_t start=(uintptr_t)addr, heap=(uintptr_t)heap_start;
    if(rd_barrier_page || !addr || (len!=4096 && len!=65536) || start%len ||
        start>UINTPTR_MAX-len || !heap_start || heap>UINTPTR_MAX-total_memory ||
        (start<heap+total_memory && heap<start+len) || !rd_barrier_query(addr,len,Perm_Rw))
        rd_nx_block("BLOCKED: GC helper allocation ownership/protection not verified");
    rd_barrier_page=addr;rd_barrier_length=len;rd_barrier_perm=Perm_Rw;
    rd_nx_stage("GC helper exact owned page registered (process lifetime)");
}
int rd_nx_gc_barrier_protect(void *addr,size_t len,int flags)
{
    rd_barrier_log("GC helper protection request",addr,len,flags,__builtin_return_address(0));
    if(addr!=rd_barrier_page || !addr || len!=rd_barrier_length ||
        (flags!=MONO_MMAP_NONE && flags!=(MONO_MMAP_READ|MONO_MMAP_WRITE)))
        rd_nx_block("BLOCKED: GC helper request outside exact non-executable policy");
    u32 next=flags==MONO_MMAP_NONE?Perm_None:Perm_Rw;
    if(!rd_barrier_query(addr,len,rd_barrier_perm))
        rd_nx_block("BLOCKED: GC helper permission before transition mismatch");
    Result rc=svcSetMemoryPermission(addr,len,next);
    char line[128];
    snprintf(line,sizeof(line),"GC helper svcSetMemoryPermission rc=0x%x requested=0x%x",(unsigned)rc,next);
    rd_nx_stage(line);
    if(R_FAILED(rc) || !rd_barrier_query(addr,len,next))
        rd_nx_block("BLOCKED: GC helper real protection transition failed");
    rd_barrier_perm=next;
    return 0;
}
