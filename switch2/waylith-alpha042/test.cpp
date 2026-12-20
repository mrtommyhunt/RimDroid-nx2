// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform42.h"
#include <cassert>
int main(){
    auto lookup=[](uint32_t t){return int(t&255);};
    uint8_t il[]={0x28,1,0,0,10,0x2d,12,0x28,2,0,0,10,0x2d,5,0x28,3,0,0,10,0x2a};
    uint8_t before[sizeof il];memcpy(before,il,sizeof il);
    for(unsigned i=0;i<19;i++){assert(!rd42::selectLinux(il,i,lookup));assert(!memcmp(before,il,sizeof il));}
    il[15]=2;assert(!rd42::selectLinux(il,sizeof il,lookup));il[15]=3;
    il[7]=0x20;assert(!rd42::selectLinux(il,sizeof il,lookup));il[7]=0x28;
    il[19]=0xff;assert(!rd42::selectLinux(il,sizeof il,lookup));il[19]=0x2a;
    assert(rd42::selectLinux(il,sizeof il,lookup));
    assert(!memcmp(il,before,7) && !memcmp(il+12,before+12,sizeof il-12));
    assert(il[7]==0x17 && !il[8] && !il[9] && !il[10] && !il[11]);
    assert(!rd42::selectLinux(il,sizeof il,lookup));
}
