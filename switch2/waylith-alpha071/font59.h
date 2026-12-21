// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd59 {
inline bool eq(const char* a,const char* b){return a && !strcmp(a,b);}
// ECMA-335: static, zero parameters, native integer or unmanaged pointer.
inline bool signature(const uint8_t* s,unsigned n){
    if(!s || n<3 || s[0] || s[1])return false;
    if(n==3)return s[2]==0x18 || s[2]==0x19;
    if(s[2]!=0x0f)return false;
    if(n==4)return s[3]==1;
    if(n<5 || s[3]!=0x11)return false;
    // Canonically encoded TypeDefOrRef for a pointed-to value type.
    unsigned t=s[4];
    if(t<128){if(n!=5)return false;}
    else if(t<192){
        if(n!=6)return false;
        t=((t&63)<<8)|s[5];
        if(t<128)return false;
    }else if(t<224){
        if(n!=8)return false;
        t=((t&31)<<24)|(unsigned(s[5])<<16)|(unsigned(s[6])<<8)|s[7];
        if(t<16384 || t>0x3ffffff)return false;
    }else return false;
    return (t>>2)!=0 && (t&3)<2;
}
inline bool allow(const char* owner,const char* stub,bool shared,unsigned token,const char* lib,const char* name,const uint8_t* sig,unsigned n){
    // Alpha066 observed static void SetCurrentContext(ImGuiContext*).
    static constexpr uint8_t ctx67[]={0,1,1,15,17,0x81,0xac};
    if(token==0x060012d4u)
        return shared && eq(owner,"Brutal.ImGui.dll") &&
            eq(stub,"com.rlabrecque.steamworks.net.dll") &&
            eq(lib,"imgui") && eq(name,"SetCurrentContext") &&
            sig && n==sizeof ctx67 && !memcmp(sig,ctx67,n);
    // Alpha060 hardware: static void* MemAlloc(native unsigned int).
    static constexpr uint8_t alloc[]={0,1,15,1,25};
    if(token==0x0600129du)
        return shared && eq(owner,"Brutal.ImGui.dll") &&
            eq(stub,"com.rlabrecque.steamworks.net.dll") &&
            eq(lib,"imgui") && eq(name,"MemAlloc") &&
            sig && n==sizeof alloc && !memcmp(sig,alloc,n);
    static constexpr uint8_t atlas[]={0,2,1,15,17,0x81,0x6c,15,17,0x81,0xa4};
    if(token==0x06001202u)
        return eq(owner,"Brutal.ImGui.dll") && eq(stub,shared?"com.rlabrecque.steamworks.net.dll":"Brutal.ImGui.dll") &&
            eq(lib,"imgui") && eq(name,"ImFontAtlas_SetFontLoader") &&
            sig && n==sizeof atlas && !memcmp(sig,atlas,n);
    return token==0x060002fbu && eq(owner,"RimWorld.dll") &&
        eq(stub,shared?"com.rlabrecque.steamworks.net.dll":"RimWorld.dll") &&
        eq(lib,"imgui_freetype") && eq(name,"GetFontLoader") && signature(sig,n);
}
}

