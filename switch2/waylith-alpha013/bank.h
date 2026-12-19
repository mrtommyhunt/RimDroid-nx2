// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "bounds.h"
#include "branches.h"
#include <atomic>
#include <cstring>
#include <kaihen.h>
#include <switch/arm/cache.h>

// One compiler thread, one personality jump, one method. No callable
// entrypoint is exported. Keep all backing alive through process exit.
namespace rd12 {
static Jit code{};
static RdWindow span, islands;
static RdBranches links;
alignas(16) static unsigned char stubs[RdBranches::bytes];
static uintptr_t methodRW;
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
extern "C" void* Rd12Reserve(size_t n){
    using namespace rd12;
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
    publish(span,(uintptr_t)p,data,16);
    phase.store(3);
    WaylithStartupTrace("RyuJIT: personality jump verified");
}
extern "C" bool Rd12Method(void* p,size_t n){
    using namespace rd12;
    require(mine() && phase.load()==3 && span.fresh((uintptr_t)p,n),
            "BLOCKED: second, foreign or invalid method allocation");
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
    WaylithStartupTrace("RyuJIT: bound first method and private BRANCH26 pool");
}
extern "C" void* Rd13ReserveStub(void* site,void* write,void* target,unsigned op,int delta){
    using namespace rd12;
    const uintptr_t t=(uintptr_t)target;
    require(mine() && phase.load()==4 && !delta && t && !(t&3) &&
            (t<span.base || t>=islands.base+islands.capacity) && perm(t,4,Perm_Rx),
            "BLOCKED: jump target permission, ownership or addend");
    uintptr_t dest=links.add((uintptr_t)site,(uintptr_t)write,t,op);
    require(dest!=0,"BLOCKED: BRANCH26 bounds, opcode, duplicate or capacity");
    return (void*)dest;
}
extern "C" void Rd13Stage(void* dest,const void* bytes){
    using namespace rd12;
    require(mine() && phase.load()==4 && links.count &&
        (uintptr_t)dest==islands.base+16*(links.count-1),"BLOCKED: island identity");
    memcpy(stubs+16*(links.count-1),bytes,16);
}
static void rd13Check(bool mapped){
    using namespace rd12;
    for(size_t i=0;i<links.count;++i){
        const auto& link=links.links[i];
        uint32_t word;
        memcpy(&word,(const void*)(mapped?link.pc:links.rw+(link.pc-links.hot)),4);
        const void* slot=mapped?(const void*)(islands.base+i*16):stubs+i*16;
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
    if(links.count)publish(islands,islands.base,stubs,links.count*16);
    publish(span,(uintptr_t)p,data,n);
    rd13Check(true);
    if(links.count)WaylithStartupTrace("RyuJIT: branch and jump stub RX readback PASS");
    phase.store(5);
    WaylithStartupTrace("RyuJIT: first method bytes verified before nibble map; no invocation");
    FILE* log=output; output=nullptr;
    alphaEnd(log,"intentional stop before runtime entry publication; no managed invocation");
    svcExitProcess();
    abort();
}
