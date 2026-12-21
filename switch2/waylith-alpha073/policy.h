// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdint.h>
#include <stdatomic.h>
static _Atomic uintptr_t fixed73;
static atomic_uint hints73;
static _Atomic uint64_t last73;
static uint64_t delay73(uintptr_t old,uint64_t now){
    if(!now || !old || old!=atomic_load(&fixed73))return 0;
    uint64_t start=atomic_load(&last73);
    return start && now>=start && now-start<50000000 ? 50000000-(now-start):0;
}
static void retire73(uintptr_t old){
    if(old)atomic_compare_exchange_strong(&fixed73,&old,(uintptr_t)0);
}
static void track73(uintptr_t chain,uint64_t now){
    atomic_store(&hints73,0);
    atomic_store(&last73,now);
    atomic_store(&fixed73,chain);
}
// Only a successful but suboptimal operation on the tracked chain qualifies.
static int defer73(uintptr_t chain,int result,int individual){
    if(!chain || chain!=atomic_load(&fixed73) || result!=VK_SUBOPTIMAL_KHR ||
       (individual!=VK_SUCCESS && individual!=VK_SUBOPTIMAL_KHR))return 0;
    return atomic_fetch_add(&hints73,1)<60;
}
