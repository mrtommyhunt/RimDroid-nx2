// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bounds.h"
#include "branches.h"
#include <atomic>
#include <cstring>
#include <kaihen.h>
#include <switch/arm/cache.h>

// Single-thread CoreLib startup window. Immutable RX remains pinned through process exit.
#include "ledger.h"
namespace rd12 {
static Handle startup=INVALID_HANDLE;
static unsigned pinned;
static std::atomic<bool> armed{false};
static bool active=false;
static RdLedger ledger;
static size_t tokenNow;
static std::atomic<size_t> published{0};
static Jit code{};
static RdWindow span, islands;
static RdBranches links;
alignas(16) static unsigned char stubs[RdBranches::bytes];
static uintptr_t methodRW;
static unsigned char jump[16];
static uintptr_t methodStart;
static size_t methodSize;
static Handle owner=INVALID_HANDLE;
static std::atomic<unsigned> phase{0};
static void require(bool ok,const char* why){
    if(!ok){WaylithStartupTrace(why);abort();}
}
static bool perm(uintptr_t addr,size_t n,u32 expected){
    MemoryInfo mi{}; u32 page=0;
    return R_SUCCEEDED(svcQueryMemory(&mi,&page,addr)) && mi.perm==expected &&
        addr>=mi.addr && addr-mi.addr<mi.size && n<=mi.size-(addr-mi.addr);
}
static bool mine(){
    return phase.load(std::memory_order_acquire)>=2 && owner==threadGetCurHandle();
}
static void publish(RdWindow& window,uintptr_t to,const void* src,size_t n){
    require(mine() && src && window.fresh(to,n),"BLOCKED: JIT range, overlap or owner");
    auto* rx=reinterpret_cast<unsigned char*>(to);
    const size_t off=to-span.base;
    auto* rw=static_cast<unsigned char*>(code.rw_addr)+off;
    require(perm(to,n,Perm_Rx) && perm((uintptr_t)rw,n,Perm_Rw),"BLOCKED: JIT permissions");
    require(R_SUCCEEDED(jitTransitionToWritable(&code)),"BLOCKED: JIT staging");
    memcpy(rw,src,n);
    KaihenJitRange range{off,n};
    require(R_SUCCEEDED(kaihenJitPublishRanges(&code,&range,1)),"BLOCKED: JIT publish");
    armICacheInvalidate(rx,n);
    require(perm(to,n,Perm_Rx) && perm((uintptr_t)rw,n,Perm_Rw) && !memcmp(rx,src,n),
            "BLOCKED: JIT readback");
    window.end=to-window.base+n;
    fprintf(output,"RyuJIT exact RX offset=%zu bytes=%zu verified\n",off,n);
    if(!alphaSync(output))svcExitProcess();
}
}
extern "C" void Rd15Gate();
static void rd15Reset();
extern "C" void* Rd12Reserve(size_t n){
    using namespace rd12;
    Rd15Gate();
    unsigned empty=0;
    require(output && n && !(n&4095) && n<=4*1024*1024 &&
        phase.compare_exchange_strong(empty,1),"BLOCKED: JIT reservation size or second heap");
    WaylithStartupTrace("RyuJIT: reserving isolated code heap");
    owner=threadGetCurHandle();
    n+=RdBranches::bytes;
    require(owner!=INVALID_HANDLE && R_SUCCEEDED(jitCreate(&code,n)) &&
        code.type==JitType_SetProcessMemoryPermission && code.size==n &&
        code.rw_addr && code.rx_addr && code.src_addr && code.rw_addr!=code.src_addr &&
        code.rx_addr!=code.src_addr && code.rw_addr!=code.rx_addr &&
        perm((uintptr_t)code.rx_addr,n,Perm_Rx) && perm((uintptr_t)code.rw_addr,n,Perm_Rw),
        "BLOCKED: JIT backend or permissions");
    span.base=(uintptr_t)code.rx_addr;
    require(!(span.base&4095) && span.base<=UINTPTR_MAX-n,"BLOCKED: heap alignment or overflow");
    span.capacity=n-RdBranches::bytes;
    islands.base=span.base+span.capacity;
    islands.capacity=RdBranches::bytes;
    require(islands.extend(islands.base,RdBranches::bytes),"BLOCKED: island reservation");
    links.pool=islands.base;
    phase.store(2,std::memory_order_release);
    return code.rx_addr;
}
extern "C" bool Rd12Commit(void* p,size_t n){
    using namespace rd12;
    if(!mine() || !span.fits((uintptr_t)p,1,span.capacity))return false;
    require(span.extend((uintptr_t)p,n),"BLOCKED: JIT non-contiguous logical commit");
    return true;
}
extern "C" void Rd12Jump(void* p,const void* data,void* target){
    using namespace rd12;
    uintptr_t actual=0; uint32_t ins[2]{};
    memcpy(ins,data,8); memcpy(&actual,(const char*)data+8,8);
    require(mine() && phase.load()==2 && (uintptr_t)p==span.base &&
            ins[0]==0x58000050 && ins[1]==0xd61f0200 && target &&
            actual==(uintptr_t)target && perm(actual,4,Perm_Rx),"BLOCKED: ARM64 personality jump");
    memcpy(jump,data,16);
    publish(span,(uintptr_t)p,data,16);
    phase.store(3);
    WaylithStartupTrace("RyuJIT: personality jump verified");
}
extern "C" bool Rd12Method(void* p,size_t n){
    using namespace rd12;
    Rd15Gate();
    if(phase.load()==9)rd15Reset();
    require(mine() && phase.load()==3 && span.fresh((uintptr_t)p,n),
            "BLOCKED: nested, foreign or invalid method allocation");
    methodStart=(uintptr_t)p;
    methodSize=n;
    phase.store(4);
    WaylithStartupTrace("RyuJIT: method reserved; compiler writing private data");
    return true;
}
extern "C" void Rd13Hot(void* headerRW,void* start,void* writable,size_t size){
    using namespace rd12;
    const uintptr_t h=(uintptr_t)headerRW, x=(uintptr_t)start, w=(uintptr_t)writable;
    require(mine() && phase.load()==4 && !links.hot && h && h<=UINTPTR_MAX-methodSize &&
            size>=4 && x>=methodStart && size<=methodSize && x-methodStart<=methodSize-size &&
            w>=h && w-h==x-methodStart && !(x&3) && !(w&3) &&
            (h+methodSize<=span.base || h>=islands.base+islands.capacity),"BLOCKED: hot buffer identity");
    methodRW=h; links.hot=x;links.rw=w;links.size=size;
    WaylithStartupTrace("RyuJIT: bound method and private BRANCH26 pool");
}
extern "C" void* Rd13ReserveStub(void* site,void* write,void* target,unsigned op,int delta){
    using namespace rd12;
    const uintptr_t t=(uintptr_t)target;
    require(mine() && phase.load()==4 && !delta && t && !(t&3) &&
            (t<span.base || t>=islands.base+islands.capacity) && perm(t,4,Perm_Rx),
            "BLOCKED: jump target permission, ownership or addend");
    uintptr_t dest=links.add((uintptr_t)site,(uintptr_t)write,t,op);
    require(dest!=0 && links.count*16<=islands.capacity-islands.end,"BLOCKED: BRANCH26 bounds, opcode, duplicate or capacity");
    return (void*)dest;
}
extern "C" void Rd13Stage(void* dest,const void* bytes){
    using namespace rd12;
    require(mine() && phase.load()==4 && links.count &&
        (uintptr_t)dest==links.pool+16*(links.count-1),"BLOCKED: island identity");
    memcpy(stubs+16*(links.count-1),bytes,16);
}
static void rd13Check(bool mapped){
    using namespace rd12;
    for(size_t i=0;i<links.count;++i){
        const auto& link=links.links[i];
        uint32_t word;
        memcpy(&word,(const void*)(mapped?link.pc:links.rw+(link.pc-links.hot)),4);
        const void* slot=mapped?(const void*)(links.pool+i*16):stubs+i*16;
        require(perm(link.target,4,Perm_Rx) && links.check(i,word,slot),
                "BLOCKED: branch destination or jump literal mismatch");
    }
}
extern "C" void Rd12Finish(void* p,const void* data,size_t n){
    using namespace rd12;
    require(mine() && phase.load()==4 && methodStart==(uintptr_t)p && methodSize==n && methodRW && methodRW==(uintptr_t)data && p!=data,"BLOCKED: RyuJIT final buffer");
    rd13Check(false);
    fprintf(output,"RyuJIT verified BRANCH26 relocations=%zu\n",links.count);
    if(!alphaSync(output))svcExitProcess();
    if(links.count)publish(islands,links.pool,stubs,links.count*16);
    publish(span,(uintptr_t)p,data,n);
    rd13Check(true);
    if(links.count)WaylithStartupTrace("RyuJIT: branch and jump stub RX readback PASS");
    phase.store(5);
    WaylithStartupTrace("RyuJIT: method bytes verified before nibble map");
}
#include "metadata.h"
#include <pthread.h>
namespace rd12 {
static RdMeta meta{};
static size_t records, seen, nextInfo;
static uintptr_t priorEnd;
static u64 allowed;
}
static void rd15Reset(){
    using namespace rd12;
    require(mine() && published.load(std::memory_order_acquire)==ledger.count &&
        ledger.count<RdLedger::limit && islands.end<=islands.capacity,
        "BLOCKED: method count or prior publication");
    links=RdBranches{};
    links.pool=islands.base+islands.end;
    meta={};
    seen=records=nextInfo=priorEnd=methodRW=tokenNow=0;
    phase.store(3);
}
namespace rd12 {
struct Reader {
    std::atomic<u64> passed{0};
};
static void* readOnly(void* arg){
    if(phase.load(std::memory_order_acquire)!=7)return arg;
    auto* reader=static_cast<Reader*>(arg);
    for(unsigned core=0;core<32;++core){
        const u64 bit=1ULL<<core;
        if(!(allowed&bit))continue;
        if(R_FAILED(svcSetThreadCoreMask(threadGetCurHandle(),core,bit)) ||
           (unsigned)svcGetCurrentProcessorNumber()!=core)return arg;
        auto* base=reinterpret_cast<void*>(span.base);
        auto* body=reinterpret_cast<void*>(methodStart);
        auto* pool=reinterpret_cast<void*>(links.pool);
        armICacheInvalidate(base,16);
        armICacheInvalidate(body,methodSize);
        if(links.count)armICacheInvalidate(pool,links.count*16);
        if(memcmp(base,jump,16) || memcmp(body,(const void*)methodRW,methodSize) ||
           (links.count && memcmp(pool,stubs,links.count*16)) ||
           (unsigned)svcGetCurrentProcessorNumber()!=core)return arg;
        reader->passed.fetch_or(bit,std::memory_order_release);
    }
    return nullptr;
}
}
extern "C" void Rd14Begin(size_t token,uintptr_t entry,uintptr_t unwind,size_t bytes,size_t count,bool valid){
    using namespace rd12;
    require(mine() && phase.load()==5 && valid && entry==links.hot && count && count<=256 &&
            bytes>=8*count && RdMeta::contains(methodStart,methodSize,unwind,bytes) &&
            unwind>=entry+links.size,"BLOCKED: method identity, GC info or unwind layout");
    require(ledger.canAdd(entry,links.size,token),"BLOCKED: method token or ledger bounds");
    tokenNow=token;
    meta={entry,unwind,links.size,bytes};
    records=count;
    nextInfo=unwind;
    fprintf(output,"CoreCLR method token=0x%08x hot=%zu unwind records=%zu bytes=%zu\n",
        (unsigned)token,links.size,count,bytes);
    WaylithStartupTrace("CoreCLR: checking ARM64 unwind records");
}
extern "C" void Rd14Record(uintptr_t base,size_t codeRva,size_t infoRva,size_t limitRva,unsigned personality){
    using namespace rd12;
    require(mine() && phase.load()==5 && seen<records && codeRva<=UINTPTR_MAX-base &&
        infoRva<=UINTPTR_MAX-base,"BLOCKED: unwind RVA overflow");
    uintptr_t pc=base+codeRva, info=base+infoRva;
    require(info==nextInfo && meta.record(pc,info,4,8) && (!seen?pc==meta.hot:pc>=priorEnd),
        "BLOCKED: unwind range or order");
    uint32_t head;
    memcpy(&head,(void*)info,4);
    size_t len=(head&0x3ffffu)*4;
    require((head&(1u<<20)) && meta.record(pc,info,len,8),"BLOCKED: ARM64 unwind header");
    require(limitRva<=UINTPTR_MAX-base && limitRva>infoRva &&
        meta.record(pc,info,len,limitRva-infoRva),"BLOCKED: unwind extent");
    nextInfo=base+limitRva;
    uint32_t actual;
    memcpy(&actual,(const void*)(nextInfo-4),4);
    require(actual==personality,"BLOCKED: unwind personality RVA");
    priorEnd=pc+len;
    ++seen;
}
extern "C" void Rd14Map(bool lookup){
    using namespace rd12;
    require(mine() && phase.load()==5 && seen && seen==records && nextInfo==meta.unwind+meta.unwindSize &&
            lookup,"BLOCKED: nibble map or unwind count");
    phase.store(6);
    WaylithStartupTrace("CoreCLR: method lookup and ARM64 unwind layout PASS");
}
extern "C" void Rd14Sync(void* entry,size_t bytes,bool lookup){
    using namespace rd12;
    require(mine() && phase.load()==6 && (uintptr_t)entry==meta.hot && lookup &&
        RdMeta::contains(methodStart,methodSize,meta.hot,bytes),"BLOCKED: final JIT entry or extent");
    require(R_SUCCEEDED(svcGetInfo(&allowed,InfoType_CoreMask,CUR_PROCESS_HANDLE,0)) &&
        allowed && (allowed&(allowed-1)) && allowed<=UINT32_MAX,"BLOCKED: available cores");
    WaylithStartupTrace("CoreCLR: synchronizing pinned native reader; data checks only");
    Reader reader;
    pthread_t t{};
    phase.store(7,std::memory_order_release);
    require(pthread_create(&t,nullptr,readOnly,&reader)==0,"BLOCKED: reader creation");
    void* status=nullptr;
    require(pthread_join(t,&status)==0,"BLOCKED: reader join");
    u64 passed=reader.passed.load(std::memory_order_acquire);
    fprintf(output,"CoreCLR reader mask=0x%llx allowed=0x%llx JIT reported bytes=%zu\n",
        (unsigned long long)passed,(unsigned long long)allowed,bytes);
    require(!status && passed==allowed,"BLOCKED: reader affinity or comparison");
    rd13Check(true);
    phase.store(8);
    WaylithStartupTrace("CoreCLR: all allowed cores native readback PASS");
}
extern "C" void Rd15Arm(){
    using namespace rd12;
    Handle h=threadGetCurHandle();
    unsigned core=svcGetCurrentProcessorNumber();
    require(output && h!=INVALID_HANDLE && core<32 && !armed.load() &&
        R_SUCCEEDED(svcSetThreadCoreMask(h,core,1ULL<<core)) &&
        (unsigned)svcGetCurrentProcessorNumber()==core,"BLOCKED: startup affinity");
    pinned=core;
    startup=h;
    armed.store(true,std::memory_order_release);
    WaylithStartupTrace("Alpha015: pinned startup thread; only CoreLib Setup window permitted");
}
extern "C" void Rd15Gate(){
    using namespace rd12;
    require(armed.load(std::memory_order_acquire) && startup==threadGetCurHandle() &&
        (unsigned)svcGetCurrentProcessorNumber()==pinned,"BLOCKED: foreign managed transition or affinity change");
    require(active,"BLOCKED: managed transition outside Setup");
}
extern "C" void Rd15SetupBegin(){
    using namespace rd12;
    require(armed.load(std::memory_order_acquire) && startup==threadGetCurHandle() &&
            !active && phase.load()==0,"BLOCKED: unexpected Setup caller");
    active=true;
    Rd15Gate();
    WaylithStartupTrace("CoreCLR: entering original AppContext.Setup call site");
}
extern "C" void Rd15Ready(uintptr_t entry){
    using namespace rd12;
    Rd15Gate();
    require(mine() && phase.load(std::memory_order_acquire)==8 && entry==meta.hot &&
        ledger.add(entry,meta.hotSize,tokenNow),"BLOCKED: invalid JIT entry handoff");
    armICacheInvalidate((void*)span.base,16);
    armICacheInvalidate((void*)methodStart,methodSize);
    if(links.count)armICacheInvalidate((void*)links.pool,links.count*16);
    rd13Check(true);
    published.store(ledger.count,std::memory_order_release);
    phase.store(9,std::memory_order_release);
    WaylithStartupTrace("CoreCLR: verified entry ready for PublishFinalCodeAddress; no return inferred");
}
extern "C" void Rd15Dispatch(uintptr_t pc){
    using namespace rd12;
    Rd15Gate();
    require(pc && !(pc&3) && perm(pc,4,Perm_Rx),"BLOCKED: prestub target permission");
    size_t count=published.load(std::memory_order_acquire);
    if(!count)return;
    require(mine() && phase.load()==9 && count==ledger.count,"BLOCKED: incomplete publication");
    bool inside=pc>=span.base && pc-span.base<code.size;
    require(!inside || ledger.entry(pc),"BLOCKED: unregistered code heap target");
    // A prestub can also return a precode that dispatches to the method.
    for(size_t i=0;i<count;i++)
        armICacheInvalidate((void*)ledger.entries[i].pc,ledger.entries[i].bytes);
    if(islands.end)armICacheInvalidate((void*)islands.base,islands.end);
    armICacheInvalidate((void*)span.base,16);
    WaylithStartupTrace(inside?"CoreCLR: prestub returning registered JIT entry":"CoreCLR: prestub returning external RX dispatch target");
}
extern "C" void Rd15Returned(){
    using namespace rd12;
    Rd15Gate();
    require(mine() && phase.load()==9 && published.load()==ledger.count && ledger.count,
        "BLOCKED: Setup returned without verified compilation");
    active=false;
    fprintf(output,"CoreCLR: AppContext.Setup returned; verified methods=%zu stubs=%zu\n",ledger.count,islands.end/16);
    WaylithStartupTrace("CoreCLR: managed AppContext.Setup returned PASS");
    FILE* log=output;output=nullptr;
    alphaEnd(log,"intentional stop after Setup; no completed coreclr_initialize, Probe or game execution");
    svcExitProcess();
    abort();
}
