// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd43 {
inline bool matches(const char* image,const char* name,unsigned token,const uint8_t* sig,unsigned len){
    return image && name && token==0x060020c9 && !strcmp(image,"Waylith") &&
        !strcmp(name,"RegisterPosixSignal") && sig && len>=3 &&
        (sig[0]==0 || sig[0]==0x20) && sig[1]<=8 && len>=3u+sig[1] && sig[2]==1;
}
}
