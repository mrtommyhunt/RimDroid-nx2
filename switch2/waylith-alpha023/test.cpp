// SPDX-License-Identifier: GPL-3.0-or-later
#include "ledger.h"
#include <cassert>
int main(){
    RdLedger l;
    const size_t nil=0x06000000;
    assert(!l.add(0x1000,228,nil,7));
    assert(l.add(0x1000,32,0x06000acd));
    for(unsigned mask=0;mask<7;++mask) assert(!l.add(0x1020,228,nil,mask));
    assert(!l.add(0x1020,228,0x07000000,7));
    assert(!l.add(0x101c,228,nil,7));
    assert(!l.add(0x1021,228,nil,7));
    assert(!l.add(0x1020,UINTPTR_MAX,nil,7));
    assert(l.add(0x1020,228,nil,7));
    assert(l.entries[1].kind==7 && l.entry(0x1020));
    assert(!l.add(0x1200,228,nil));
    while(l.count<RdLedger::limit) assert(l.add(0x1200+4*l.count,4,0x06000001));
    assert(!l.add(0x2000,228,nil,7));
}
