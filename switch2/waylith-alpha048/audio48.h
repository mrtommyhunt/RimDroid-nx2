// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd48 {
inline bool matches(const char* image,const char* name,unsigned token,const uint8_t* s,unsigned n){
    return image && !strcmp(image,"Waylith") && token==0x06000149 &&
        name && !strcmp(name,"InitializeAudio") && s && n>=3 &&
        (s[0]==0 || s[0]==0x20) && s[1]<=8 && n>=3u+s[1] && s[2]==1;
}
}
