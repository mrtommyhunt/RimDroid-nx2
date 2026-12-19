// SPDX-License-Identifier: GPL-3.0-or-later
#include "bounds.h"
#include <cassert>
int main(){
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
