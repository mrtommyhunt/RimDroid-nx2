// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <string.h>
namespace rd36 {
inline bool folder(const char* image,const char* lib,const char* name){
    return image && lib && name && !strcmp(image,"RimWorld.dll") &&
        (!strcmp(lib,"shell32.dll") || !strcmp(lib,"Shell32.dll") || !strcmp(lib,"shell32")) &&
        !strcmp(name,"SHGetKnownFolderPath");
}
// Static int (ref Guid, uint/int, IntPtr, out IntPtr). Reject unfamiliar metadata.
inline bool signature(const uint8_t* s,unsigned n){
    // Alpha036 capture: Guid*, uint32, native int, byref native int.
    static const uint8_t ptr[]={0,4,8,15,17,0x80,0xe5,9,24,16,24};
    if(s && n==sizeof ptr && !memcmp(s,ptr,n))return true;
    if(!s || n<10 || s[0]!=0 || s[1]!=4 || s[2]!=8 || s[3]!=16 || s[4]!=17)return false;
    unsigned width=s[5]<128?1:s[5]<192?2:s[5]<224?4:0;
    if(!width || n!=9+width)return false;
    s+=5+width;
    return (s[0]==8 || s[0]==9) && s[1]==24 && s[2]==16 && s[3]==24;
}
inline bool directory(const char* name){
    struct stat st{};
    return name && stat(name,&st)==0 && S_ISDIR(st.st_mode);
}
inline int32_t checked(bool present,const void* guid,uint32_t flags,uintptr_t token,void** result){
    static const uint8_t low[]={0xa4,0xa1,0x20,0xa5,0x80,0x17,0xf6,0x4f,0xbd,0x18,0x16,0x73,0x43,0xc5,0xaf,0x16};
    if(!result)return -2147024809;
    *result=nullptr;
    if(!guid || token || (flags & ~0xc000u) || memcmp(guid,low,16))return -2147024809;
    if(!present)return -2147024893;
    static const char16_t path[]=u"/switch/waylith-alpha030-game";
    *result=malloc(sizeof path);
    if(!*result)return -2147024882;
    memcpy(*result,path,sizeof path);
    return 0;
}
}
