// Game-window registration. Every successful admission owns a PAL reference.
namespace rd12 {
static Mutex rd32TableLock{},rd32RootLock{};
struct Rd32Lock {
    Mutex* lock;
    explicit Rd32Lock(Mutex* m):lock(m){mutexLock(lock);}
    ~Rd32Lock(){mutexUnlock(lock);}
};
static std::atomic<unsigned> rd32Suspend{0},rd32Paused{0},rd32Restart{0};
static bool accepting=false;
static void rd32Close(){
    Rd32Lock lock(&rd32TableLock);
    accepting=false;
    require(!workers.count()&&!writer.owner.load(),"BLOCKED: Alpha032 game returned with live workers or writer");
}
}
extern "C" void Rd32GC(unsigned event){
    using namespace rd12;
    if(event==0)rd32Suspend.fetch_add(1,std::memory_order_relaxed);
    if(event==1)rd32Paused.fetch_add(1,std::memory_order_relaxed);
    if(event==2)rd32Restart.fetch_add(1,std::memory_order_relaxed);
}
extern "C" void* Rd32Enter(){
    using namespace rd12;
    Handle h=threadGetCurHandle();
    require(armed.load(std::memory_order_acquire)&&h!=INVALID_HANDLE&&h!=startup,"BLOCKED: Alpha032 worker identity");
    auto* reg=LibnxRegisterCurrentThread();
    require(reg!=nullptr,"BLOCKED: Alpha032 PAL worker registration");
    require(pinned<32 && R_SUCCEEDED(svcSetThreadCoreMask(h,pinned,1ULL<<pinned)) &&
        (unsigned)svcGetCurrentProcessorNumber()==pinned,"BLOCKED: Alpha032 worker affinity");
    {
        Rd32Lock lock(&rd32TableLock);
        require(accepting && active && rd22Game && rd18.started && rd18.module && workers.add(h),
            "BLOCKED: Alpha032 worker window, capacity or duplicate");
    }
    Rd15Gate();
    fprintf(output,"Alpha032 managed worker registered handle=%x core=%u live=%u\n",unsigned(h),pinned,workers.count());
    fflush(output);
    return reg;
}
extern "C" void Rd32Leave(void* token){
    using namespace rd12;
    Rd15Gate();
    Handle h=threadGetCurHandle();
    require(token && !writer.mine(h) && !stubWriter.mine(h),"BLOCKED: Alpha032 worker exit during publication");
    require(LibnxUnregisterThread(static_cast<LibnxThreadRegistration*>(token)),"BLOCKED: Alpha032 PAL worker teardown");
    Rd32Lock lock(&rd32TableLock);
    require(workers.remove(h),"BLOCKED: Alpha032 worker teardown identity");
    fprintf(output,"Alpha032 managed worker retired handle=%x live=%u\n",unsigned(h),workers.count());
    fflush(output);
}
extern "C" void Rd32Acquire(bool stub){
    using namespace rd12;
    Rd15Gate();
    auto& lease=stub?stubWriter:writer;
    Handle h=threadGetCurHandle();
    require(!lease.mine(h),"BLOCKED: Alpha032 nested writer");
    for(unsigned n=0;n<50000;n++){
        if(lease.take(h))return;
        if(n==1000)WaylithStartupTrace("Alpha032 waiting for publication owner");
        svcSleepThread(100000);
    }
    require(false,"BLOCKED: Alpha032 publication contention timeout");
}
extern "C" void Rd32Release(bool stub){
    using namespace rd12;
    Handle h=threadGetCurHandle();
    require((stub?stubWriter:writer).drop(h),"BLOCKED: Alpha032 foreign writer release");
}
