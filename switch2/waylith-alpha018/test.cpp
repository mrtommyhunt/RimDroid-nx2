// SPDX-License-Identifier: GPL-3.0-or-later
#include "probe.h"
#include <cassert>
int main(){
    Rd18Probe p;
    int m=0;
    assert(!p.bind(&m,true));
    p.started=true;
    assert(!p.bind(nullptr,true) && !p.bind(&m,false));
    assert(p.bind(&m,true) && !p.bind(&m,true));
    assert(!p.allow(&p,0x06000002) && !p.allow(&m,0x06000003));
    assert(p.allow(&m,0x06000001) && !p.success(0,42));
    assert(p.allow(&m,0x06000002));
    assert(!p.success(-1,42) && !p.success(0,0) && p.success(0,42));
}
