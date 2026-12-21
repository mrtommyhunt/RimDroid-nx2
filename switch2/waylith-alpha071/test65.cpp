// SPDX-License-Identifier: GPL-3.0-or-later
#include "policy65.h"
#include <cassert>
int main(){
    using rd65::match;
    assert(match(0x06003e30,"System.Private.CoreLib","Scope","Dispose"));
    assert(match(0x0600003e,"RimWorld","Bootstrap","GetAudioMixer"));
    assert(match(0x06001742,"UnityStubs","AudioMixer",".ctor"));
    assert(!match(0x06003e30,"UnityStubs","Scope","Dispose"));
    assert(!match(0x06003e30,"System.Private.CoreLib","Lock","Dispose"));
    assert(!match(0x06003e30,"System.Private.CoreLib","Scope","Exit"));
    assert(!match(0x06003e31,"System.Private.CoreLib","Scope","Dispose"));
    assert(!match(0x0600003e,nullptr,"Bootstrap","GetAudioMixer"));
    assert(!match(0x06001742,"UnityStubs",nullptr,".ctor"));
    assert(!match(0x06001742,"UnityStubs","AudioMixer",nullptr));
}

