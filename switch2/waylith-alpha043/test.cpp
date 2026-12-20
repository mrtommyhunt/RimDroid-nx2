// SPDX-License-Identifier: GPL-3.0-or-later
#include "signal43.h"
#include <cassert>
int main(){
    uint8_t s[]={0x20,1,1,0x11,0x21};
    const char* name="RegisterPosixSignal";
    auto check=[&](unsigned n){return rd43::matches("Waylith",name,0x060020c9,s,n);};
    assert(check(5));
    for(unsigned n=0;n<4;n++)assert(!check(n));
    assert(!rd43::matches("Other",name,0x060020c9,s,5));
    assert(!rd43::matches("Waylith","Register",0x060020c9,s,5));
    assert(!rd43::matches("Waylith",name,0x060020c8,s,5));
    s[2]=8;assert(!check(5));
    s[2]=1;s[0]=0x10;assert(!check(5));
    s[0]=0;assert(check(5));
}
