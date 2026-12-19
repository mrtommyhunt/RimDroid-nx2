// SPDX-License-Identifier: GPL-3.0-or-later
#include "ledger.h"
#include <cassert>
#include "branches.h"
int main(){
    static RdLedger l;
    static RdBranches b;
    const size_t cap=RdBranches::poolBytes;
    assert(RdBranches::fits(1023*16,cap,2));
    assert(!RdBranches::fits(1023*16,1024*16,2));
    assert(RdBranches::fits(cap-16,cap,1));
    assert(!RdBranches::fits(cap,cap,1));
    assert(!RdBranches::fits(cap+16,cap,1));
    assert(!RdBranches::fits(1,cap,1));
    assert(!RdBranches::fits(0,cap,1025));
    b.hot=0x10000; b.rw=0x20000; b.pool=0x30000; b.size=8192;
    assert(!b.add(b.hot,b.rw,0x90000000,0));
    for(unsigned i=0;i<1024;i++){
        assert(b.add(b.hot+i*4,b.rw+i*4,0x90000000,0x94000000)==b.pool+16*i);
        if(!i)assert(!b.add(b.hot,b.rw,0x90000000,0x94000000));
    }
    assert(!b.add(b.hot+4096,b.rw+4096,0x90000000,0x94000000));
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
    assert(!l.add(0x10000,228,nil,7));
}
