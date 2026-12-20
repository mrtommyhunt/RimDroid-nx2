// SPDX-License-Identifier: GPL-3.0-or-later
#include "caller46.h"
#include <cassert>
int main(){
    rd46::Plan plan;
    uint8_t a[]={2,0x16,0x14,0x28,0xc9,0x20,0,6,0x7d,1,0,0,4,0x16,0x14,0x28,0xc9,0x20,0,6,0x26,0x2a};
    uint8_t b[sizeof a];
    for(unsigned i=0;i<sizeof a;i++){
        memcpy(b,a,sizeof a);assert(!plan.apply(b,i));assert(!memcmp(a,b,sizeof a));
    }
    memcpy(b,a,sizeof a);b[20]=0x6f;
    assert(!plan.apply(b,sizeof b) && b[3]==0x28 && plan.unexpected==0x6f);
    memcpy(b,a,sizeof a);assert(plan.apply(b,sizeof b) && plan.count==2);
    assert(b[3]==0x26 && b[4]==0x26 && b[5]==0x14 && b[6]==0 && b[7]==0 && b[8]==0x7d);
    assert(b[15]==0x26 && b[20]==0x26);
    uint8_t c[]={0x21,0x28,0xc9,0x20,0,6,0x26,0,0,0x26,0x2a};
    assert(!plan.apply(c,sizeof c));
    uint8_t d[]={0x45,255,255,255,255,0x2a};
    assert(!plan.apply(d,sizeof d));
    uint8_t e[]={0xfe,6,1,0,0,6,0x28,0xc9,0x20,0,6,0xa2,0x2a};
    assert(plan.apply(e,sizeof e) && plan.count==1);
}
