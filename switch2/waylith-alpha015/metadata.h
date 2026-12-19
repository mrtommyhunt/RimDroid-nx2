// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
struct RdMeta {
    uintptr_t hot, unwind;
    size_t hotSize, unwindSize;
    static bool contains(uintptr_t base,size_t size,uintptr_t p,size_t n){
        return base && size<=UINTPTR_MAX-base && n && n<=size &&
               p>=base && p-base<=size-n;
    }
    bool record(uintptr_t pc,uintptr_t info,size_t length,size_t recordBytes) const {
        return !((pc|info|length|recordBytes)&3) && recordBytes>=8 &&
               contains(hot,hotSize,pc,length) && contains(unwind,unwindSize,info,recordBytes);
    }
};
