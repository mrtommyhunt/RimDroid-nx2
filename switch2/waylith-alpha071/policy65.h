// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string.h>
namespace rd65 {
inline const char* module(unsigned t){
    switch(t){
    case 0x06003e30: return "System.Private.CoreLib";
    case 0x0600003e: return "RimWorld";
    case 0x06001742: return "UnityStubs";
    default: return nullptr;
    }
}
inline bool match(unsigned t,const char* m,const char* c,const char* n){
    const char* expected=module(t);
    if(!expected || !m || !c || !n || strcmp(expected,m))return false;
    switch(t){
    case 0x06003e30: return !strcmp(c,"Scope") && !strcmp(n,"Dispose");
    case 0x0600003e: return !strcmp(c,"Bootstrap") && !strcmp(n,"GetAudioMixer");
    case 0x06001742: return !strcmp(c,"AudioMixer") && !strcmp(n,".ctor");
    default: return false;
    }
}
}

