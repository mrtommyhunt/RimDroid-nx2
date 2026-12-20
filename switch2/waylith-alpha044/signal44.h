// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd44 {
inline bool helper(const char* image,const char* name,unsigned token,const uint8_t* sig,unsigned len){
    static const uint8_t expected[]={0,2,0x12,0x8e,0x2d,0x11,0x8e,0x45,0x15,0x12,0x82,5,1,0x12,0x81,0x20};
    return image && name && !strcmp(image,"Waylith") && !strcmp(name,"RegisterPosixSignal") &&
        token==0x060020c9 && sig && len==sizeof expected && !memcmp(sig,expected,len);
}
inline bool registration(bool armed,const char* name,unsigned token,const uint8_t* sig,unsigned len,
                         const uint8_t* il,unsigned n,unsigned clauses){
    static const uint8_t expected[]={0,2,0x12,0x97,0x6c,0x11,0x97,0x64,0x15,0x12,0x82,0x20,1,0x12,0x97,0x68};
    static const uint8_t unsupported[]={0x73,0xe5,0x1a,0,6,0x7a};
    return armed && name && !strcmp(name,"Register") && token==0x06007b02 && !clauses &&
        sig && len==sizeof expected && !memcmp(sig,expected,len) &&
        il && n==sizeof unsupported && !memcmp(il,unsupported,n);
}
// System.Private.CoreLib 10.0.12-dev: newobj PosixSignalRegistration::.ctor(); ret
static const uint8_t replacement[]={0x73,1,0x7b,0,6,0x2a};
inline int32_t pid(bool ok,uint64_t raw){return ok && raw && raw<=0x7fffffff ? (int32_t)raw : -1;}
}
