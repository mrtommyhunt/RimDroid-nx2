// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "gc_prereq.h"
#include "libnx_threads.h"
struct RegistryWorker {
 std::atomic<LibnxThreadRegistration*> reg{nullptr};
 std::atomic<unsigned> ticks{0};
 std::atomic<bool> ready{false},stop{false},clean{false};
};
static void* registryWorker(void* arg){
 auto* w=static_cast<RegistryWorker*>(arg);
 auto* r=LibnxRegisterCurrentThread();
 auto* duplicate=r?LibnxRegisterCurrentThread():nullptr;
 bool dup=r&&r==duplicate;
 if(dup&&!LibnxUnregisterThread(duplicate))dup=false;
 w->reg.store(dup?r:nullptr,std::memory_order_release);
 w->ready.store(true,std::memory_order_release);
 while(!w->stop.load(std::memory_order_acquire)){
  w->ticks.fetch_add(1,std::memory_order_relaxed);
  svcSleepThread(1000000);
 }
 bool clean=r&&LibnxUnregisterThread(r);
 w->clean.store(clean&&dup,std::memory_order_release);
 return arg;
}
static int WaylithRegistryProbe(FILE* out){
 if(!envIsSyscallHinted(0x32)||!envIsSyscallHinted(0x33)){
  fprintf(out,"Actual runtime registry: BLOCKED (hints missing)\n");fflush(out);return 2;
 }
 auto* main=LibnxRegisterCurrentThread();
 if(!main)return 1;
 auto* duplicate=LibnxRegisterCurrentThread();
 if(duplicate!=main||!LibnxUnregisterThread(duplicate))alphaGcFatal(out,"main registry refcount");
 RegistryWorker w[2];pthread_t t[2];unsigned started=0;bool ok=true;
 for(unsigned i=0;i<2;i++){
  if(pthread_create(&t[i],nullptr,registryWorker,&w[i])){ok=false;break;}started++;
 }
 for(unsigned i=0;i<started;i++){
  for(unsigned j=0;j<500&&!w[i].ready.load(std::memory_order_acquire);j++)svcSleepThread(1000000);
  ok=ok&&w[i].ready.load(std::memory_order_acquire)&&w[i].reg.load(std::memory_order_acquire);
 }
 if(started!=2)ok=false;
 if(ok){
  auto* first=w[0].reg.load(std::memory_order_acquire);
  bool foreign=!LibnxUnregisterThread(first);
  fprintf(out,"Runtime registry duplicate refcount and foreign removal rejection: %s\n",foreign?"PASS":"FAIL");
  fprintf(out,"Registry checkpoint: actual LibnxPauseRegisteredThread -> FlushProcessWriteBuffers -> resume\n");
  fflush(out);if(fsync(fileno(out)))ok=false;
  if(ok){
   ThreadContext ctx{};
   bool paused=LibnxPauseRegisteredThread(first,&ctx);
   if(paused){
    unsigned before=w[0].ticks.load(std::memory_order_acquire);
    LibnxFlushProcessWriteBuffers(); // must leave the already paused worker paused
    svcSleepThread(20000000);
    bool stable=before==w[0].ticks.load(std::memory_order_acquire);
    bool resumed=LibnxResumeRegisteredThread(first);
    if(!resumed)alphaGcFatal(out,"runtime registry resume failed");
    bool advanced=false;
    for(unsigned j=0;j<500&&!advanced;j++){advanced=w[0].ticks.load(std::memory_order_acquire)!=before;if(!advanced)svcSleepThread(1000000);}
    fprintf(out,"Registry held worker stable=%d resumed advanced=%d context valid=%d\n",stable,advanced,ctx.pc.x&&ctx.sp&&threadContextIsAArch64(&ctx));
    ok=foreign&&stable&&advanced&&ctx.pc.x&&ctx.sp&&threadContextIsAArch64(&ctx);
    if(ok){
     fprintf(out,"Registry checkpoint: rendezvous over both runnable workers\n");fflush(out);
     if(fsync(fileno(out)))ok=false;
     else for(unsigned j=0;j<16;j++)LibnxFlushProcessWriteBuffers();
    }
   }else ok=false;
  }
 }
 for(unsigned i=0;i<started;i++)w[i].stop.store(true,std::memory_order_release);
 for(unsigned i=0;i<started;i++){void* ret=nullptr;if(pthread_join(t[i],&ret))alphaGcFatal(out,"registry worker join");ok=ok&&ret==&w[i]&&w[i].clean.load(std::memory_order_acquire);}
 bool mainClean=LibnxUnregisterThread(main);
 ok=ok&&mainClean;
 fprintf(out,"Actual runtime registry pause/rendezvous/resume/refcounts/teardown: %s (native only)\n",ok?"PASS":"FAIL");
 fflush(out);return ok?0:1;
}
