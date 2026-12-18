// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <switch.h>
#include <switch/runtime/env.h>
#include <atomic>
#include <pthread.h>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
struct AlphaWorker {
 std::atomic<Thread*> self{nullptr};
 std::atomic<unsigned> ticks{0};
 std::atomic<bool> stop{false};
};
static void* alphaNativeWorker(void* raw){
 auto* w=static_cast<AlphaWorker*>(raw);
 w->self.store(threadGetSelf(),std::memory_order_release);
 while(!w->stop.load(std::memory_order_acquire)){
  w->ticks.fetch_add(1,std::memory_order_release);
  svcSleepThread(1000000);
 }
 return raw;
}
[[noreturn]] static void alphaGcFatal(FILE* out,const char* why){
 fprintf(out,"FATAL GC prerequisite: %s; process exit, no runtime started.\n",why);
 fflush(out);fsync(fileno(out));svcExitProcess();abort();
}
static int WaylithGcPrereq(FILE* out){
 bool pause=envIsSyscallHinted(0x32),context=envIsSyscallHinted(0x33);
 fprintf(out,"CoreCLR actual PAL initialization hints: 0x32=%d 0x33=%d\n",pause,context);fflush(out);if(fsync(fileno(out)))return 1;
 if(!pause||!context){fprintf(out,"GC prerequisite BLOCKED: upstream InitializeFlushProcessWriteBuffers requires both hints; no syscall attempted.\n");fflush(out);return 2;}
 AlphaWorker w;pthread_t t;int rc=pthread_create(&t,nullptr,alphaNativeWorker,&w);
 fprintf(out,"Owned worker create: %d\n",rc);fflush(out);if(rc)return 1;
 Thread* th=nullptr;
 for(unsigned i=0;i<200&&!th;i++){th=w.self.load(std::memory_order_acquire);if(!th)svcSleepThread(1000000);}
 bool ok=false;
 if(th&&th!=threadGetSelf()){
  for(unsigned i=0;i<200&&!w.ticks.load(std::memory_order_acquire);i++)svcSleepThread(1000000);
  fprintf(out,"GC checkpoint: before owned worker pause\n");fflush(out);
  if(fsync(fileno(out))==0){
   Result p=threadPause(th);
   bool paused=R_SUCCEEDED(p);
   // No allocation, stdio, runtime or SDK locks while the owned worker is paused.
   if(paused){
    ThreadContext ctx{};Result c=threadDumpContext(&ctx,th);
    unsigned before=w.ticks.load(std::memory_order_acquire);
    svcSleepThread(20000000);
    bool stable=before==w.ticks.load(std::memory_order_acquire);
    Result r=threadResume(th);
    if(R_FAILED(r))alphaGcFatal(out,"owned thread resume failed");
    bool advanced=false;
    for(unsigned i=0;i<200&&!advanced;i++){advanced=w.ticks.load(std::memory_order_acquire)!=before;if(!advanced)svcSleepThread(1000000);}
    bool valid=R_SUCCEEDED(c)&&ctx.pc.x&&ctx.sp&&threadContextIsAArch64(&ctx);
    fprintf(out,"Owned worker pause rc=0x%x context rc=0x%x resume rc=0x%x\n",(unsigned)p,(unsigned)c,(unsigned)r);
    fprintf(out,"Context PC=0x%llx SP=0x%llx; paused counter stable=%d resumed counter advanced=%d\n",(unsigned long long)ctx.pc.x,(unsigned long long)ctx.sp,stable,advanced);
    ok=valid&&stable&&advanced;
   }else fprintf(out,"Owned worker pause rejected rc=0x%x\n",(unsigned)p);
  }
 }
 w.stop.store(true,std::memory_order_release);
 void* ret=nullptr;if(pthread_join(t,&ret))alphaGcFatal(out,"owned worker join failed");
 ok=ok&&ret==&w;
 fprintf(out,"Owned pause/context/resume/join prerequisite: %s (native only; NOT runtime GC)\n",ok?"PASS":"FAIL");fflush(out);return ok?0:1;
}
