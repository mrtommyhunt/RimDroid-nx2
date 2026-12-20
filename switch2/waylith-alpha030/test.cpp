#include "dynamic.h"
#include "ledger.h"
#include <cassert>
int main(){
    Rd30Registry r;
    int m[257]{},roots[257]{},module{},other{};
    assert(!r.contains(m,&module) && !r.add(m,&module,nullptr));
    assert(r.add(m,&module,roots) && r.contains(m,&module));
    assert(!r.contains(m,&other) && !r.add(m,&other,roots+1) && !r.add(m+1,&module,roots));
    for(unsigned i=1;i<256;i++)assert(r.add(m+i,&module,roots+i));
    assert(!r.add(m+256,&module,roots+256) && r.count==256);
    RdLedger l;
    assert(!l.add(0x1000,4,0x06000000,10));
    assert(l.add(0x1000,4,0x06000acd,1));
    for(unsigned i=0;i<16;i++)assert(l.canAdd(0x1004,4,0x06000000,i)==(i==7||i==10||i==11));
    assert(l.add(0x1004,8,0x06000000,10) && !l.add(0x1008,4,0x06000000,11));
    assert(l.add(0x100c,4,0x06000000,11));
}
