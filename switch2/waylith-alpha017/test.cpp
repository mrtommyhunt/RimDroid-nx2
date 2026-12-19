// SPDX-License-Identifier: GPL-3.0-or-later
#include "progress.h"
#include <cassert>
int main(){
    Rd17Progress p;
    for(unsigned i=1;i<=5;i++){
        assert(!p.complete(0,&p,1));
        assert(!p.advance(i+1,0));
        assert(!p.advance(i,i==5?0:1));
        assert(p.advance(i,i==5?1:0));
        assert(!p.advance(i,0));
    }
    assert(!p.advance(6,0));
    assert(!p.complete(0,nullptr,1));
    assert(!p.complete(-1,&p,1));
    assert(!p.complete(1,&p,1));
    assert(!p.complete(0,&p,2));
    assert(p.complete(0,&p,1));
}
