#include "workers70.h"
#include <cassert>
int main(){
    Rd32Workers w;
    assert(!w.add(0));
    for(unsigned pass=0;pass<64;++pass){
        for(unsigned i=1;i<=32;i++)assert(w.add(i) && w.has(i) && !w.add(i));
        assert(!w.add(33) && w.count()==32);
        assert(w.remove(17) && w.add(33) && !w.remove(17));
        assert(w.remove(33));
        for(unsigned i=1;i<=32;i++)if(i!=17)assert(w.remove(i));
        assert(!w.count());
    }
    Rd32Writer x;
    assert(x.take(2) && !x.take(3) && !x.drop(3) && x.drop(2));
}

