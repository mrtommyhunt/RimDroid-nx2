// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ARM64 only. The upstream generator initializes each Target to the
// corresponding stub in staging. Rebase before mapping any RX pages.
static bool rdPrepareFixup(uint8_t* staging, uintptr_t dest, size_t bytes,
                           void (*data)(uint8_t*,size_t)) {
    constexpr size_t bank=0x4000, stride=24, used=bank/stride*stride;
    static_assert(sizeof(uintptr_t)==8, "ARM64 pointer size");
    if(!staging || !data || !dest || (dest&4095) || bytes!=2*bank ||
       dest>UINTPTR_MAX-bytes) return false;
    const uintptr_t src=reinterpret_cast<uintptr_t>(staging);
    if(src>UINTPTR_MAX-bytes || (src<dest+bytes && dest<src+bytes))return false;
    auto* d=staging+bank;
    data(d,bank);
    for(size_t i=0;i<used;i+=stride){
        uintptr_t old;
        memcpy(&old,d+i,sizeof old);
        if(old!=src+i)return false;
        for(size_t j=sizeof old;j<stride;j++)if(d[i+j])return false;
    }
    for(size_t i=used;i<bank;i++)if(d[i])return false;
    for(size_t i=0;i<used;i+=stride){
        uintptr_t target=dest+i;
        memcpy(d+i,&target,sizeof target);
    }
    return true;
}
