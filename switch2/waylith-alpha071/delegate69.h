// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd69 {
inline bool valid(const char* image,unsigned token,const uint8_t* sig,unsigned n){
    // Only an ordinary managed instance Invoke returning void. The VM owns
    // and validates the full delegate signature at the multicast creation site.
    return image && !strcmp(image,"UnityStubs.dll") && (token>>24)==6 &&
        (token&0xffffffu) && sig && n>=3 && n<=256 && sig[0]==0x20 &&
        sig[1]<=16 && n>=3u+sig[1] && sig[2]==1 && (sig[1] || n==3);
}
}
