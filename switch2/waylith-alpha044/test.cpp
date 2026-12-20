// SPDX-License-Identifier: GPL-3.0-or-later
#include "signal44.h"
#include <cassert>
int main(){
    uint8_t w[]={0,2,18,142,45,17,142,69,21,18,130,5,1,18,129,32};
    uint8_t s[]={0,2,18,151,108,17,151,100,21,18,130,32,1,18,151,104};
    uint8_t il[]={115,229,26,0,6,122};
    auto test=[&](bool armed){return rd44::registration(armed,"Register",0x06007b02,s,sizeof s,il,sizeof il,0);};
    assert(rd44::helper("Waylith","RegisterPosixSignal",0x060020c9,w,sizeof w));
    assert(!rd44::helper("Other","RegisterPosixSignal",0x060020c9,w,sizeof w));
    assert(test(true) && !test(false));
    for(auto& b:s){b^=1;assert(!test(true));b^=1;}
    for(auto& b:il){b^=1;assert(!test(true));b^=1;}
    assert(rd44::pid(true,42)==42 && rd44::pid(false,42)==-1 && rd44::pid(true,0)==-1 && rd44::pid(true,0x80000000ULL)==-1);
}
