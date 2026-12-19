// SPDX-License-Identifier: GPL-3.0-or-later
#include "bounds.h"
#include <cassert>
static void branchTests();
static void metaTests();
int main(){
    metaTests();
    branchTests();
    RdWindow w;
    w.base=65536; w.capacity=8192;
    assert(!w.fresh(w.base,16));
    assert(!w.extend(65535,4096) && !w.extend(69632,4096));
    assert(!w.extend(65536,0) && !w.extend(65536,4095));
    assert(w.extend(65536,4096) && !w.extend(65536,4096));
    assert(w.fresh(65536,16)); w.end=16;
    assert(!w.fresh(65536,16) && !w.fresh(65551,2));
    assert(w.fresh(65552,4080) && !w.fresh(65552,4081));
    assert(!w.fresh(65552,SIZE_MAX) && !w.fresh(UINTPTR_MAX,8));
    assert(w.extend(69632,4096) && !w.extend(73728,4096));
    assert(w.fresh(73727,1) && !w.fresh(73728,1));
    w.base=UINTPTR_MAX-4095;
    assert(!w.fits(w.base,16,w.capacity));
}
#include "branches.h"
static void branchTests(){
    RdBranches b;
    b.hot=0x10000000; b.rw=0x20000000; b.size=2048; b.pool=0x10100000;
    assert(b.reaches(b.hot,0x8000000) && !b.reaches(b.hot,0x7fffffc));
    assert(b.reaches(b.hot,0x17fffffc) && !b.reaches(b.hot,0x18000000));
    assert(!b.site(b.hot+2,b.rw+2) && !b.site(b.hot+b.size,b.rw+b.size));
    assert(!b.site(b.hot,b.rw+4));
    assert(!b.add(b.hot,b.rw,b.hot,0x14000000));
    assert(!b.add(b.hot,b.rw,0x30000000,0));
    assert(!b.add(b.hot,b.rw,0x30000001,0x94000000));
    uint32_t stub[]={0x58000050,0xd61f0200,0x30000000,0};
    for(size_t i=0;i<256;i++){
        uint32_t op=i%2?0x14000000:0x94000000;
        assert(b.add(b.hot+4*i,b.rw+4*i,0x30000000,op)==b.pool+i*16);
        assert(!b.add(b.hot+4*i,b.rw+4*i,0x30000000,op));
        assert(b.check(i,op+0x40000+3*i,stub));
        assert(!b.check(i,op+0x40001+3*i,stub));
    }
    assert(!b.add(b.hot+1024,b.rw+1024,0x30000000,0x14000000));
    for(auto& w:stub){w^=1;assert(!b.check(0,0x94040000,stub));w^=1;}
}
#include "metadata.h"
static void metaTests(){
    RdMeta m{0x1000,0x1100,256,32};
    assert(m.record(0x1000,0x1100,256,32));
    assert(m.record(0x10fc,0x1118,4,8));
    assert(!m.record(0x1100,0x1100,4,8));
    assert(!m.record(0x1000,0x111c,4,8));
    assert(!m.record(0x1000,0x1100,0,8));
    assert(!m.record(0x1000,0x1100,4,4));
    assert(!m.record(0x1001,0x1100,4,8));
    assert(!m.record(0x1000,0x1100,SIZE_MAX,8));
    assert(!RdMeta::contains(UINTPTR_MAX-3,8,UINTPTR_MAX-3,4));
}
