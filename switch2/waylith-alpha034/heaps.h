// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <stddef.h>
#include <stdint.h>
#include "bounds.h"
#include "branches.h"

// Only the JIT writer changes cursors. Dispatch readers see immutable ranges
// through a release-published prefix and never follow the writer's selection.
struct Rd34Pool {
    static constexpr size_t limit=4, codeBytes=4*1024*1024;
    static constexpr size_t extent=codeBytes+RdBranches::poolBytes;
    struct Heap {
        RdWindow span{},islands{};
        unsigned char jump[16]{};
        std::atomic<size_t> visible{0};
    } heaps[limit]{};
    std::atomic<size_t> count{0};
    size_t selected=0;
    Heap& current(){return heaps[selected];}
    size_t index(uintptr_t p) const {
        const size_t n=count.load(std::memory_order_acquire);
        for(size_t i=0;i<n;i++){
            uintptr_t b=heaps[i].span.base;
            if(p>=b && p-b<extent)return i;
        }
        return limit;
    }
    bool separate(uintptr_t p,size_t bytes)const{
        if(!p||!bytes||bytes>UINTPTR_MAX-p)return false;
        const size_t n=count.load(std::memory_order_acquire);
        for(size_t i=0;i<n;i++){
            uintptr_t b=heaps[i].span.base;
            if(p<b+extent && b<p+bytes)return false;
        }
        return true;
    }
    bool install(uintptr_t base,size_t n){
        const size_t i=count.load();
        if(i>=limit || n!=codeBytes || (base&4095) || !separate(base,extent))return false;
        auto& h=heaps[i];
        h.span.base=base; h.span.capacity=n;
        h.islands.base=base+n; h.islands.capacity=RdBranches::poolBytes;
        if(!h.islands.extend(h.islands.base,h.islands.capacity))return false;
        selected=i;
        count.store(i+1,std::memory_order_release);
        return true;
    }
    bool select(uintptr_t p,size_t bytes){
        size_t i=index(p);
        if(i==limit || !heaps[i].span.fresh(p,bytes))return false;
        selected=i;
        return true;
    }
};
