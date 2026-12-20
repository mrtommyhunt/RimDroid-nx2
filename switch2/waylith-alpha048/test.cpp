// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio48.h"
#include <cassert>
int main(){
    uint8_t sig[]={0x20,0,1};
    const char* n="InitializeAudio";
    auto valid=[&](){return rd48::matches("Waylith",n,0x06000149,sig,3);};
    assert(valid());
    assert(!rd48::matches("other",n,0x06000149,sig,3));
    assert(!rd48::matches("Waylith","Initialize",0x06000149,sig,3));
    assert(!rd48::matches("Waylith",n,0x06000148,sig,3));
    assert(!rd48::matches("Waylith",n,0x06000149,sig,2));
    sig[0]=0;assert(valid());
    sig[2]=2;assert(!valid());
    sig[2]=1;sig[1]=2;assert(!valid());
}
