
# Alpha087: keep the same input ABI, manifests and validation checks.
journal87=host/'alpha_journal.h'
edit(journal87,'Waylith alpha085','Waylith alpha087')
edit(journal87,'static bool alphaStage(FILE* f,const char* stage){',r'''static bool alphaStage(FILE* f,const char* stage){
    // Avoid a synchronous SD journal commit for each routine JIT step.
    static const char* const routine87[]={
        "Alpha035 compile thread=", "Alpha035 publish thread=",
        "RyuJIT: method reserved; compiler writing private data",
        "RyuJIT: bound method and private BRANCH26 pool",
        "CoreCLR: checking ARM64 unwind records",
        "CoreCLR: synchronizing pinned native reader; data checks only",
        "CoreCLR: verified entry ready for PublishFinalCodeAddress; no return inferred",
        "CID: initial static dispatch cell verified RW and helper RX"
    };
    static unsigned counts87[sizeof(routine87)/sizeof(*routine87)]={};
    for(unsigned i=0;i<sizeof(routine87)/sizeof(*routine87);++i){
        if((i<2 ? strncmp(stage,routine87[i],strlen(routine87[i])) : strcmp(stage,routine87[i]))!=0) continue;
        unsigned n=__atomic_add_fetch(&counts87[i],1u,__ATOMIC_RELAXED);
        if(n>8 && n%256!=0)return true;
        break;
    }''')
# Raise only the normal 512 MiB backing request. Keep alias and other callers intact.
vm87=r/'src/native/libs/Common/nxvm.c'
edit(vm87,'    unsigned char *p = aligned_alloc(PAGE, backing_bytes);',r'''    unsigned char *p = NULL;
    if (!data_alias && backing_bytes == ((size_t)512 << 20)) {
        p = aligned_alloc(PAGE, (size_t)1024 << 20);
        if (p) backing_bytes = (size_t)1024 << 20;
    }
    if (!p) p = aligned_alloc(PAGE, backing_bytes);''')
subprocess.check_call(['git','-C',str(r),'diff','--check'])
