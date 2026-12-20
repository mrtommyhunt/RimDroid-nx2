// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd52 {
inline bool profiler(bool missing,unsigned token,const char* ns,const char* name,const char* method,const uint8_t* sig,unsigned len){
    return missing && token==0x0600050d && ns && !strcmp(ns,"Waylith.Profiling") &&
        name && !strcmp(name,"ProfilerWorker") && method && !strcmp(method,"Shutdown") &&
        sig && len==3 && sig[0]==0 && sig[1]==0 && sig[2]==1;
}
// An exact two-path getter only. Use its own fallback if the intrinsic is unavailable.
template<class F> bool portable(uint8_t* il,unsigned n,F kind){
    if(!il || n!=19 || il[0]!=0x28 || il[5]!=0x2c || il[6]!=6 ||
       il[7]!=0x28 || il[12]!=0x2a || il[13]!=0x28 || il[18]!=0x2a)return false;
    uint32_t a,b,c;
    memcpy(&a,il+1,4);memcpy(&b,il+8,4);memcpy(&c,il+14,4);
    if(kind(a)!=1 || kind(b)!=2 || kind(c)!=3)return false;
    memcpy(il,il+13,6);
    return true;
}
}
