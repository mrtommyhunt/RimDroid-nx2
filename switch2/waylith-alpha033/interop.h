// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace rd33 {
inline bool eq(const char* a,const char* b){return a&&b&&!strcmp(a,b);}
inline bool steam(const char* lib){return eq(lib,"steam_api")||eq(lib,"steam_api64")||eq(lib,"libsteam_api.so");}
inline bool allowed(const char* image,const char* lib,const char* name){
    if(!image||!lib||!name||!*name)return false;
    if(steam(lib))return eq(image,"com.rlabrecque.steamworks.net.dll") &&
        (!strncmp(name,"SteamAPI_",9)||!strncmp(name,"SteamInternal_",14));
    if(eq(lib,"WaylithNX2"))return (eq(image,"Brutal.Vulkan.dll")&&eq(name,"Rd22Lookup")) ||
        (eq(image,"Waylith.Windowing.dll")&&eq(name,"Rd22Surface"));
    return eq(image,"Brutal.Vulkan.dll") &&
        (eq(lib,"vulkan")||eq(lib,"libvulkan.so")||eq(lib,"libvulkan.so.1")) &&
        (eq(name,"vkGetInstanceProcAddr")||eq(name,"vkCreateInstance")||eq(name,"vkEnumerateInstanceVersion")||
         eq(name,"vkEnumerateInstanceExtensionProperties")||eq(name,"vkEnumerateInstanceLayerProperties"));
}
struct Scope {
    uint32_t thread;
    const void* stub;
    const void* module;
    unsigned token;
    bool matches(uint32_t h,const void* s,const void* m)const{
        return h && h==thread && s && s==stub && m && m==module &&
            (token>>24)==6 && (token&0xffffff);
    }
};
// Validate the static signature shape before providing any native fallback.
// Compressed TypeDefOrRef indices have 1, 2 or 4 bytes.
inline bool typed(const uint8_t* p,size_t n,size_t& i,uint8_t type){
    if(i>=n||p[i++]!=type||i>=n)return false;
    unsigned v=p[i++];
    unsigned extra=v<128?0:v<192?1:v<224?3:9;
    if(extra>3||extra>n-i)return false;
    v&=extra==3?31:extra==1?63:127;
    while(extra--){v=(v<<8)|p[i++];}
    return (v>>2)!=0 && (v&3)!=3;
}
enum Api { Unknown, Init, Running, Restart, Shutdown, Callbacks };
inline Api classify(const char* name,const uint8_t* p,size_t n){
    if(!p||n<3||p[0]!=0)return Unknown;
    if(n==3 && !p[1]){
        if(p[2]==2 && eq(name,"SteamAPI_IsSteamRunning"))return Running;
        if(p[2]==1 && eq(name,"SteamAPI_Shutdown"))return Shutdown;
        if(p[2]==1 && eq(name,"SteamAPI_RunCallbacks"))return Callbacks;
    }
    if(eq(name,"SteamAPI_RestartAppIfNecessary") && p[1]==1 && p[2]==2){
        size_t i=3;
        if((n==4 && p[3]==9)||(typed(p,n,i,0x11)&&i==n))return Restart;
    }
    if(eq(name,"SteamInternal_SteamAPI_Init")&&p[1]==2){
        size_t i=2;
        if(typed(p,n,i,0x11)&&typed(p,n,i,0x12)&&i+1==n&&p[i]==0x18)return Init;
    }
    return Unknown;
}
}
