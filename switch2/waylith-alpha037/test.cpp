// SPDX-License-Identifier: GPL-3.0-or-later
#include "folder.h"
#include <cassert>
int main(){
    assert(rd36::folder("RimWorld.dll","shell32.dll","SHGetKnownFolderPath"));
    assert(!rd36::folder("other.dll","shell32.dll","SHGetKnownFolderPath"));
    uint8_t s[]={0,4,8,16,17,128,9,9,24,16,24};
    assert(rd36::signature(s,sizeof s));
    for(unsigned n=0;n<sizeof s;n++)assert(!rd36::signature(s,n));
    s[10]=8;assert(!rd36::signature(s,sizeof s));
    uint8_t low[]={0xa4,0xa1,0x20,0xa5,0x80,0x17,0xf6,0x4f,0xbd,0x18,0x16,0x73,0x43,0xc5,0xaf,0x16};
    void* p=nullptr;
    uint8_t capture[]={0,4,8,15,17,128,229,9,24,16,24};
    assert(rd36::signature(capture,sizeof capture));
    for(unsigned i=0;i<sizeof capture;i++){
        assert(!rd36::signature(capture,i));
        capture[i]^=1;
        assert(!rd36::signature(capture,sizeof capture));
        capture[i]^=1;
    }
    assert(rd36::directory(".") && !rd36::directory(__FILE__));
    assert(rd36::checked(false,low,0,0,&p)==-2147024893 && !p);
    assert(rd36::checked(true,low,1,0,&p)==-2147024809 && !p);
    assert(rd36::checked(true,low,0,1,&p)==-2147024809 && !p);
    assert(!rd36::checked(true,low,0,0,&p));
    assert(!memcmp(p,u"/switch/waylith-alpha030-game",sizeof u"/switch/waylith-alpha030-game"));
    free(p);
    low[0]=0;assert(rd36::checked(true,low,0,0,&p)<0 && !p);
}
