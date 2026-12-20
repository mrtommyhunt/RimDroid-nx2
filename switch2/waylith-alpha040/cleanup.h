// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd40 {
inline bool cleanup(const char* owner,const char* target,bool shared,unsigned token,
                    const char* lib,const char* entry,const uint8_t* s,unsigned n){
    if(!owner || !target || !lib || !entry || !s || token!=0x0600002c ||
       strcmp(owner,"Brutal.Stb.dll") || strcmp(lib,"stb") || strcmp(entry,"stbi_image_free") ||
       strcmp(target,shared?"com.rlabrecque.steamworks.net.dll":owner))return false;
    // static void with one native integer or unmanaged void/byte pointer
    if(n<4 || s[0]!=0 || s[1]!=1 || s[2]!=1)return false;
    return (n==4 && (s[3]==24 || s[3]==25)) ||
           (n==5 && s[3]==15 && (s[4]==1 || s[4]==5));
}
}
