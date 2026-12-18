// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <switch.h>
#include <kaihen.h>
#include <switch/arm/cache.h>
#include <atomic>
#include <cstring>
#include <pthread.h>
// Separate, bounded publication state; not installed as CoreCLR's MapRW adapter.
struct AlphaSlot {
 Jit jit{}; unsigned published=0; Handle owner=INVALID_HANDLE; bool reader=false;
};
static int alphaPublish(AlphaSlot& s,unsigned off,unsigned bytes){
 if(threadGetCurHandle()!=s.owner||s.reader)return -5;
 if(bytes!=8||(off!=0&&off!=64))return -2;
 unsigned bit=off?2:1;if(s.published&bit)return -3;
 KaihenJitRange range{off,bytes};
 if(R_FAILED(kaihenJitPublishRanges(&s.jit,&range,1)))return -4;
 s.published|=bit;return 0;
}
struct AlphaJitReader {
 void* rx; unsigned core; int first,second;
 AlphaJitReader(void* address,unsigned targetCore):rx(address),core(targetCore),first(-1),second(-1){}
};
static void* alphaJitReader(void* arg){
 auto* r=static_cast<AlphaJitReader*>(arg);
 if(R_FAILED(svcSetThreadCoreMask(threadGetCurHandle(),r->core,1u<<r->core))||svcGetCurrentProcessorNumber()!=r->core)return arg;
 armICacheInvalidate(r->rx,8);armICacheInvalidate(static_cast<char*>(r->rx)+64,8);
 r->first=reinterpret_cast<int(*)()>(r->rx)();
 r->second=reinterpret_cast<int(*)()>(static_cast<char*>(r->rx)+64)();
 return arg;
}
static int WaylithJitProbe(FILE* out){
 AlphaSlot s;Result rc=jitCreate(&s.jit,4096);
 fprintf(out,"SDK JIT create rc=0x%x backend=%d\n",(unsigned)rc,(int)s.jit.type);fflush(out);
 if(R_FAILED(rc)){if(s.jit.src_addr)alphaGcFatal(out,"partial JIT creation uncertain");return 1;}
 bool ok=false;
 Handle selfHandle=threadGetCurHandle();s32 oldCore=-1;u64 oldMask=0,allowed=0;
 bool pinned=false;unsigned publisher=svcGetCurrentProcessorNumber(),other=32;
 if(publisher<32&&R_SUCCEEDED(svcGetThreadCoreMask(&oldCore,&oldMask,selfHandle))&&oldMask<=UINT32_MAX&&
    R_SUCCEEDED(svcGetInfo(&allowed,InfoType_CoreMask,CUR_PROCESS_HANDLE,0))){
   for(unsigned i=0;i<32;i++)if(i!=publisher&&(allowed&(UINT64_C(1)<<i))){other=i;break;}
   if(other<32&&R_SUCCEEDED(svcSetThreadCoreMask(selfHandle,publisher,1u<<publisher)))pinned=true;
 }
 if(pinned&&svcGetCurrentProcessorNumber()==publisher&&s.jit.type==JitType_SetProcessMemoryPermission&&s.jit.rw_addr!=s.jit.src_addr&&s.jit.rx_addr!=s.jit.rw_addr&&s.jit.size==4096){
  s.owner=threadGetCurHandle();
  rc=jitTransitionToWritable(&s.jit);
  if(R_SUCCEEDED(rc)){
   auto* w=static_cast<unsigned char*>(jitGetRwAddr(&s.jit));auto* x=static_cast<unsigned char*>(jitGetRxAddr(&s.jit));
   memset(w,0,4096);
   rc=jitTransitionToExecutable(&s.jit); // zero only, before any reader exists
   if(R_SUCCEEDED(rc)){
    const uint32_t first[]={0x52800540u,0xd65f03c0u},second[]={0x52800560u,0xd65f03c0u};
    memcpy(w,first,sizeof first);memcpy(w+64,second,sizeof second);
    int p=alphaPublish(s,0,8);
    armICacheInvalidate(x,128);
    uint32_t untouched=1;memcpy(&untouched,x+64,4);
    bool separated=p==0&&!memcmp(x,first,8)&&untouched==0;
    int q=alphaPublish(s,64,8);
    bool guards=alphaPublish(s,0,8)==-3&&alphaPublish(s,4096,8)==-2&&alphaPublish(s,1,8)==-2;
    fprintf(out,"Exact staged publication #1=%d #2=%d untouched neighbor=%d overwrite/bounds rejected=%d\n",p,q,separated,guards);
    fflush(out);
    if(separated&&q==0&&guards&&!memcmp(x+64,second,8)){
     if(other<32){
      AlphaJitReader reader{x,other};pthread_t t;
      s.reader=true;
      bool held=alphaPublish(s,0,8)==-5;
      fprintf(out,"JIT reader checkpoint: known ARM64 code, reader core=%u; publication during lease rejected=%d\n",other,held);fflush(out);
      if(fsync(fileno(out))==0&&!pthread_create(&t,nullptr,alphaJitReader,&reader)){
       void* ret=nullptr;if(pthread_join(t,&ret))alphaGcFatal(out,"JIT reader join failed");
       ok=held&&ret==&reader&&reader.first==42&&reader.second==43;
       fprintf(out,"Staged RX returned %d,%d expected 42,43; reader joined before close\n",reader.first,reader.second);
      }
      s.reader=false;
     }
    }
   }
  }
 }
 if(R_FAILED(jitClose(&s.jit)))alphaGcFatal(out,"JIT mapping close failed");
 if(pinned){s32 checkCore=-1;u64 checkMask=0;
  if(R_FAILED(svcSetThreadCoreMask(selfHandle,oldCore,(u32)oldMask))||
     R_FAILED(svcGetThreadCoreMask(&checkCore,&checkMask,selfHandle))||checkCore!=oldCore||checkMask!=oldMask)
      alphaGcFatal(out,"publisher affinity restoration failed");
 }
 fprintf(out,"Exact range staged native JIT publication: %s (NOT CoreCLR JIT)\n",ok?"PASS":"FAIL");fflush(out);return ok?0:1;
}
