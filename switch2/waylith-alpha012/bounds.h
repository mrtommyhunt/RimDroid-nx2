// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
struct RdWindow {
    uintptr_t base=0;
    size_t capacity=0, committed=0, end=0;
    bool fits(uintptr_t p,size_t n,size_t bound) const {
        return base && bound<=capacity && capacity<=UINTPTR_MAX-base &&
               p>=base && p-base<bound && n && n<=bound-(p-base);
    }
    bool extend(uintptr_t p,size_t n){
        if(!fits(p,n,capacity)||((p|n)&4095)||p-base!=committed)return false;
        committed+=n;
        return true;
    }
    bool fresh(uintptr_t p,size_t n) const {
        return fits(p,n,committed) && p-base>=end;
    }
};
