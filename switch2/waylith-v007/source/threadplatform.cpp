// Adapted from pixelomer/dotnet-runtime 4a1e59e, MIT; see UPSTREAM-LICENSE.txt.
#include "pal/threadnative.h"
#include <stdint.h>
extern "C" {
#include <switch/kernel/thread.h>
#include <switch/kernel/svc.h>
#include <switch/result.h>
}

bool NativeGetCurrentStackBounds(void** low, void** high)
{
    if (!low || !high) return false;
    *low = *high = nullptr;
    Thread* thread = threadGetSelf();
    if (!thread || !thread->stack_sz) return false;
    uintptr_t base = reinterpret_cast<uintptr_t>(thread->stack_mirror ? thread->stack_mirror : thread->stack_mem);
    if (!base || thread->stack_sz > UINTPTR_MAX - base) return false;
    uintptr_t sp;
    __asm__ volatile("mov %0, sp" : "=r"(sp));
    if (sp < base || sp >= base + thread->stack_sz) return false;
    *low = reinterpret_cast<void*>(base);
    *high = reinterpret_cast<void*>(base + thread->stack_sz);
    return true;
}

bool NativeSetThreadPriority(pthread_t thread, int relativePriority)
{
    if (relativePriority != -15 && relativePriority != 15 &&
        (relativePriority < -2 || relativePriority > 2)) return false;
    // libounce does not expose a lifetime-safe foreign pthread handle.
    if (!pthread_equal(thread, pthread_self())) return false;
    Handle handle = threadGetCurHandle();
    if (handle == INVALID_HANDLE) return false;
    u64 allowed = 0;
    if (R_FAILED(svcGetInfo(&allowed, InfoType_PriorityMask, CUR_PROCESS_HANDLE, 0)) || !allowed) return false;
    // libounce newlib pthread workers start at 0x3b. Horizon numbers decrease as priority
    // increases. Map normal to that baseline and clamp to the actual process
    // capability mask, not a fabricated POSIX scheduling policy/range.
    int desired = 0x3b - relativePriority;
    int selected = -1, distance = 128;
    for (int priority = 0; priority < 64; ++priority) {
        if (!(allowed & (UINT64_C(1) << priority))) continue;
        int delta = priority > desired ? priority - desired : desired - priority;
        if (delta < distance) { selected = priority; distance = delta; }
    }
    return selected >= 0 && R_SUCCEEDED(svcSetThreadPriority(handle, selected));
}

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
static bool stack_check(FILE* f, const char* label, void** low, void** high)
{
    bool ok = NativeGetCurrentStackBounds(low, high);
    volatile unsigned char local = 0;
    uintptr_t p = reinterpret_cast<uintptr_t>(&local);
    ok = ok && p >= reinterpret_cast<uintptr_t>(*low) && p < reinterpret_cast<uintptr_t>(*high);
    fprintf(f, "%s stack bounds: %s low=%p high=%p local=%p\n", label, ok?"PASS":"FAIL", *low,*high,
        reinterpret_cast<void*>(p));
    fflush(f);
    return ok;
}
struct WorkerProbe { FILE* f; pthread_t parent; void* low; void* high; bool ok; };
static void* worker_probe(void* arg)
{
    WorkerProbe* w = static_cast<WorkerProbe*>(arg);
    w->ok = stack_check(w->f,"Worker",&w->low,&w->high);
    bool foreign = !NativeSetThreadPriority(w->parent,0);
    bool invalid = !NativeSetThreadPriority(pthread_self(),99);
    s32 before=-1, after=-1;
    Handle h=threadGetCurHandle();
    Result rc=svcGetThreadPriority(&before,h);
    // Only exercise the real setter with a known unchanged worker priority.
    u64 mask=0;
    bool allowed=R_SUCCEEDED(svcGetInfo(&mask,InfoType_PriorityMask,CUR_PROCESS_HANDLE,0))
        && (mask & (UINT64_C(1)<<0x3b));
    bool same=R_SUCCEEDED(rc) && before==0x3b && allowed && NativeSetThreadPriority(pthread_self(),0)
        && R_SUCCEEDED(svcGetThreadPriority(&after,h)) && after==before;
    fprintf(w->f,"Foreign priority rejected: %s\nInvalid priority rejected: %s\nWorker self same-priority: %s before=%d after=%d rc=0x%x\n",
        foreign?"PASS":"FAIL",invalid?"PASS":"FAIL",same?"PASS":"FAIL",before,after,(unsigned)rc);
    fflush(w->f);
    w->ok = w->ok && foreign && invalid && same;
    return w;
}
extern "C" int WaylithThreadSmoke(FILE* f)
{
    if (!f) return 1;
    void* low=nullptr; void* high=nullptr;
    bool ok=stack_check(f,"Main",&low,&high);
    bool invalid=!NativeGetCurrentStackBounds(nullptr,&high);
    fprintf(f,"Null output rejected: %s\n",invalid?"PASS":"FAIL"); fflush(f);
    WorkerProbe w{f,pthread_self(),nullptr,nullptr,false};
    pthread_attr_t attr;
    int rc=pthread_attr_init(&attr);
    if(rc) { fprintf(f,"pthread_attr_init failed: %d\n",rc); fflush(f); return 1; }
    rc=pthread_attr_setstacksize(&attr,2*1024*1024);
    pthread_t t;
    if(!rc) rc=pthread_create(&t,&attr,worker_probe,&w);
    pthread_attr_destroy(&attr);
    fprintf(f,"pthread create: %d\n",rc); fflush(f);
    if(rc) return 1;
    void* result=nullptr;
    rc=pthread_join(t,&result);
    if(rc) { fprintf(f,"pthread join failed: %d; abort to avoid live stack references\n",rc); fflush(f); fsync(fileno(f)); abort(); }
    bool disjoint = reinterpret_cast<uintptr_t>(high)<=reinterpret_cast<uintptr_t>(w.low)
        || reinterpret_cast<uintptr_t>(w.high)<=reinterpret_cast<uintptr_t>(low);
    fprintf(f,"pthread join: %s\nStack ranges disjoint: %s\n",result==&w?"PASS":"FAIL",disjoint?"PASS":"FAIL"); fflush(f);
    return (ok && invalid && w.ok && result==&w && disjoint)?0:1;
}
