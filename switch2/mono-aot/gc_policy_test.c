// SPDX-License-Identifier: GPL-3.0-or-later
// Host-only policy regression with deliberately synthetic SDK responses.
// Does not validate Horizon permission changes or GC synchronization.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <setjmp.h>
#include <stddef.h>
typedef uint32_t u32;typedef uint64_t u64;typedef int Result;
typedef struct {u64 addr,size;u32 type,attr,perm,ipc_refcount,device_refcount,padding;} MemoryInfo;
enum {MemType_Heap=5,Perm_None=0,Perm_Rw=3,MONO_MMAP_NONE=0,MONO_MMAP_READ=1,MONO_MMAP_WRITE=2,MONO_MMAP_EXEC=4};
#define R_SUCCEEDED(x) ((x)==0)
#define R_FAILED(x) ((x)!=0)
static intptr_t heap_start=0x100000;static size_t total_memory=0x10000;
static int fail_svc,wrong_type,writes;
static u32 permission=Perm_Rw;
static jmp_buf fault;
static void rd_nx_stage(const char *s){(void)s;}
static void rd_nx_block(const char *s){(void)s;longjmp(fault,1);}
static Result svcQueryMemory(MemoryInfo *m,u32 *p,u64 addr){
    (void)p;*m=(MemoryInfo){.addr=addr,.size=4096,.type=wrong_type?1:MemType_Heap,.perm=permission};return 0;
}
static Result svcSetMemoryPermission(void *addr,u64 len,u32 perm){
    (void)addr;(void)len;writes++;if(fail_svc)return 1;permission=perm;return 0;
}
#include "gc_barrier.inc"
#define REJECT(expr) do {if(!setjmp(fault)){expr;assert(!"unexpected acceptance");}}while(0)
int main(void){
    void *page=(void*)0x200000;
    REJECT(rd_nx_gc_barrier_register((void*)heap_start,4096));
    REJECT(rd_nx_gc_barrier_register((void*)0x200001,4096));
    wrong_type=1; REJECT(rd_nx_gc_barrier_register(page,4096));wrong_type=0;
    rd_nx_gc_barrier_register(page,4096);
    REJECT(rd_nx_gc_barrier_register((void*)0x300000,4096));
    REJECT(rd_nx_gc_barrier_protect((void*)0x300000,4096,MONO_MMAP_NONE));
    REJECT(rd_nx_gc_barrier_protect(page,8192,MONO_MMAP_NONE));
    REJECT(rd_nx_gc_barrier_protect(page,4096,MONO_MMAP_EXEC));
    assert(writes==0);
    assert(!rd_nx_gc_barrier_protect(page,4096,MONO_MMAP_NONE)&&permission==Perm_None);
    assert(!rd_nx_gc_barrier_protect(page,4096,MONO_MMAP_READ|MONO_MMAP_WRITE)&&permission==Perm_Rw);
    wrong_type=1; REJECT(rd_nx_gc_barrier_protect(page,4096,MONO_MMAP_NONE));wrong_type=0;
    fail_svc=1; REJECT(rd_nx_gc_barrier_protect(page,4096,MONO_MMAP_NONE));
    puts("HOST mock GC ownership/permission policy PASS (not hardware)");
}
