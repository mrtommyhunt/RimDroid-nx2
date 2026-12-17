// SPDX-License-Identifier: MIT
// Original experimental replacement for mono-codeman-libnx.c.
// The upstream MIT-licensed header supplies the exact JitAreaNode ABI.
#include "mono-codeman-libnx.h"
#include <kaihen.h>
#include <switch.h>
#include <switch/arm/cache.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>

typedef struct Node {
    JitAreaNode abi; // must be first
    struct Node *next;
    unsigned char *published; // one byte per 4-byte word
    pthread_t owner;
    Handle reader; // one explicitly leased diagnostic reader at a time
    Handle owner_handle;
} Node;
static Node *head;
// This experiment has no runtime switch or environment override.
extern void rd_nx_stage(const char *);
int rd_nx_static_only(void) { return 1; }
__attribute__((noreturn)) void rd_nx_block(const char *reason) {
    rd_nx_stage(reason);
    abort();
}
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static size_t reserved;
static unsigned count;
#define LIMIT (64u*1024u*1024u)
#define MAX_AREA (4u*1024u*1024u)
#define MAX_COUNT 128u

// Provides a link-time marker proving this source object replaced the original.
unsigned rd_nx_staging_abi(void) { return 12; }

static Node *lookup(void *address, JIT_AREA_LOOKUP kind, ptrdiff_t *offset) {
    uintptr_t p=(uintptr_t)address;
    for(Node *n=head;n;n=n->next) {
        uintptr_t x=(uintptr_t)jitGetRxAddr(&n->abi.nativeJit);
        uintptr_t w=(uintptr_t)jitGetRwAddr(&n->abi.nativeJit);
        size_t sz=n->abi.nativeJit.size;
        if(kind!=JIT_AREA_LOOKUP_BY_RW && p>=x && p-x<sz) {
            if(offset)*offset=(ptrdiff_t)(p-x);
            return n;
        }
        if(kind!=JIT_AREA_LOOKUP_BY_RX && p>=w && p-w<sz) {
            if(offset)*offset=(ptrdiff_t)(p-w);
            return n;
        }
    }
    return NULL;
}
JitAreaNode *nx_jit_new(size_t size) {
    if(rd_nx_static_only()) rd_nx_block("BLOCKED: dynamic executable allocation nx_jit_new");
    if(!size||size>MAX_AREA)return NULL;
    size=(size+4095u)&~(size_t)4095u;
    pthread_mutex_lock(&lock);
    if(count>=MAX_COUNT || size>LIMIT-reserved){pthread_mutex_unlock(&lock);return NULL;}
    Node *n=calloc(1,sizeof(*n));
    if(!n){pthread_mutex_unlock(&lock);return NULL;}
    n->published=calloc(size/4,1);
    if(!n->published){free(n);pthread_mutex_unlock(&lock);return NULL;}
    Result rc=jitCreate(&n->abi.nativeJit,size);
    if(R_FAILED(rc))goto fail;
    Jit *j=&n->abi.nativeJit;
    if(j->type!=JitType_SetProcessMemoryPermission ||
       !jitGetRwAddr(j)||!jitGetRxAddr(j)||
       jitGetRwAddr(j)==jitGetRxAddr(j)||j->size!=size)goto close_fail;
    rc=jitTransitionToWritable(j);
    if(R_FAILED(rc))goto close_fail;
    memset(jitGetRwAddr(j),0,size);
    // Establish a known zero backing before any entry point is handed out.
    rc=jitTransitionToExecutable(j);
    if(R_FAILED(rc))goto close_fail;
    n->owner=pthread_self();n->owner_handle=threadGetCurHandle();
    n->next=head;head=n;reserved+=size;count++;
    pthread_mutex_unlock(&lock);
    return &n->abi;
close_fail:
    if(R_FAILED(jitClose(&n->abi.nativeJit))) {
        // Cannot free metadata for an outstanding mapping.
        fprintf(stderr,"RimDroid JIT cleanup failure; aborting\n");abort();
    }
fail:
    free(n->published);free(n);pthread_mutex_unlock(&lock);return NULL;
}
JitAreaNode *nx_jit_find_area(void *address,JIT_AREA_LOOKUP kind,ptrdiff_t *offset) {
    pthread_mutex_lock(&lock);
    Node *n=lookup(address,kind,offset);
    pthread_mutex_unlock(&lock);
    return n?&n->abi:NULL;
}
// Explicitly publish ONLY a previously unpublished aligned code range.
// Caller must ensure readers cannot enter this range before publication and
// synchronize/invalidate their own I-cache before cross-thread entry.
int rd_nx_jit_publish_new(void *w,size_t bytes) {
    if(rd_nx_static_only()) rd_nx_block("BLOCKED: dynamic executable publication");
    if(!w||!bytes||(bytes&3))return -1;
    pthread_mutex_lock(&lock);
    ptrdiff_t off=0;
    Node *n=lookup(w,JIT_AREA_LOOKUP_BY_RW,&off);
    if(!n || !pthread_equal(n->owner,pthread_self()) || n->owner_handle!=threadGetCurHandle() || (off&3) ||
       bytes>n->abi.nativeJit.size-(size_t)off){pthread_mutex_unlock(&lock);return -2;}
    if(n->reader){pthread_mutex_unlock(&lock);return -5;}
    for(size_t i=(size_t)off/4;i<((size_t)off+bytes)/4;i++) {
        if(n->published[i]){pthread_mutex_unlock(&lock);return -3;}
    }
    KaihenJitRange range={.offset=(uint64_t)off,.size=bytes};
    Result rc=kaihenJitPublishRanges(&n->abi.nativeJit,&range,1);
    if(R_FAILED(rc)){
        fprintf(stderr,"RimDroid JIT publication failed: 0x%x\n",(unsigned)rc);
        pthread_mutex_unlock(&lock);return -4;
    }
    memset(n->published+(size_t)off/4,1,bytes/4);
    pthread_mutex_unlock(&lock);return 0;
}
// Acquire validates the entire range under the same lock as publication and close.
 // Caller must be a pinned reader, and release ONLY after returning from RX.
int rd_nx_jit_reader_acquire(void *rx,size_t bytes,unsigned core) {
    s32 preferred=-1;u64 mask=0;
    Handle self=threadGetCurHandle();
    if(!rx||!bytes||(bytes&3)||core>=32||
       R_FAILED(svcGetThreadCoreMask(&preferred,&mask,self))||
       mask!=(1ULL<<core)||svcGetCurrentProcessorNumber()!=core)return -1;
    pthread_mutex_lock(&lock);
    ptrdiff_t off=0;Node *n=lookup(rx,JIT_AREA_LOOKUP_BY_RX,&off);
    if(!n||n->owner_handle==self||(off&3)||bytes>n->abi.nativeJit.size-(size_t)off){
        pthread_mutex_unlock(&lock);return -2;
    }
    if(n->reader){pthread_mutex_unlock(&lock);return -5;}
    for(size_t i=(size_t)off/4;i<((size_t)off+bytes)/4;i++){
        if(!n->published[i]){pthread_mutex_unlock(&lock);return -3;}
    }
    n->reader=self;
    pthread_mutex_unlock(&lock);
    // SDK implementation: IC IVAU for RX range, DSB SY, ISB.
    // Fixed affinity ensures no migration between invalidation and entry.
    armICacheInvalidate(rx,bytes);
    return 0;
}
int rd_nx_jit_reader_release(void *rx) {
    pthread_mutex_lock(&lock);
    Node *n=lookup(rx,JIT_AREA_LOOKUP_BY_RX,NULL);
    if(!n||n->reader!=threadGetCurHandle()){pthread_mutex_unlock(&lock);return -2;}
    n->reader=0;pthread_mutex_unlock(&lock);return 0;
}
int rd_nx_jit_try_free(JitAreaNode *a) {
    if(!a)return -2;
    pthread_mutex_lock(&lock);
    Node **p=&head;
    while(*p && &(*p)->abi!=a)p=&(*p)->next;
    if(!*p){pthread_mutex_unlock(&lock);return -2;}
    Node *n=*p;
    if(n->reader){pthread_mutex_unlock(&lock);return -5;}
    size_t closed_size=a->nativeJit.size;
    if(!pthread_equal(n->owner,pthread_self()) || n->owner_handle!=threadGetCurHandle() || R_FAILED(jitClose(&a->nativeJit))) {
        fprintf(stderr,"RimDroid JIT close unsafe/failed\n");abort();
    }
    *p=n->next;reserved-=closed_size;count--;
    free(n->published);free(n);pthread_mutex_unlock(&lock);return 0;
}
void nx_jit_free(JitAreaNode *a) {
    if(a && rd_nx_jit_try_free(a)!=0){fputs("RimDroid: unsafe close blocked\n",stderr);abort();}
}
// The old ABI gives no range or reader-synchronization information.
// Abort rather than silently flash all staged bytes or permit live rewrites.
void nx_jit_flush_cache(JitAreaNode *node) {
    (void)node;rd_nx_block("BLOCKED: unsized Mono JIT publication");
}
void nx_jit_flush_cache_by_address(void *address) {
    (void)address;rd_nx_block("BLOCKED: unsized Mono JIT publication");
}
void mono_nx_jit_force_dispose(void) {
    while(head)nx_jit_free(&head->abi);
}

// No dynamically generated mapping can be used in this build.
int rd_nx_managed_ready(void) {
    pthread_mutex_lock(&lock);
    int ok=rd_nx_static_only() && !head && !count && !reserved;
    pthread_mutex_unlock(&lock);
    return ok;
}

