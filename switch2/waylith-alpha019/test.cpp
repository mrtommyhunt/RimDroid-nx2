#include "suite.h"
#include <cassert>
int main(){
    Rd19Policy p;
    for(unsigned i=0;i<=7;i++){
        p.selected=i;
        assert(p.accepts(i,0x06000001));
        assert(!p.accepts(i,0x06000003) && !p.accepts(i+1,0x06000001));
        assert(!p.pass(0,42));
    }
    p.mainSeen=true;
    assert(!p.pass(0,42) && !p.dependency(&p,0x06000001,true));
    p.nativeSeen=true;
    assert(p.pass(0,42));
    p.selected=6;
    assert(!p.pass(0,42) && !p.dependency(&p,0x06000001,false));
    assert(p.dependency(&p,0x06000001,true));
    int m;
    assert(!p.dependency(&m,0x06000001,true));
    assert(!p.pass(-1,42) && !p.pass(0,41) && p.pass(0,42));
}
