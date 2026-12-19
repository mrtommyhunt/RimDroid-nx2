// SPDX-License-Identifier: GPL-3.0-or-later
#include "fixup.h"
#include <assert.h>
alignas(4096) static uint8_t buf[32768];
static int bad=-1;
static void init(uint8_t* d,size_t n){
    for(size_t i=0;i+24<=n;i+=24){
        uintptr_t p=(uintptr_t)(d-n+i);
        memcpy(d+i,&p,8);
    }
    if(bad>=0)d[bad]^=1;
}
int main(){
    uintptr_t base=0x100000000ULL;
    assert(!rdPrepareFixup(buf,base+1,sizeof buf,init));
    assert(!rdPrepareFixup(buf,base,sizeof buf-1,init));
    assert(!rdPrepareFixup(buf,(uintptr_t)buf,sizeof buf,init));
    assert(!rdPrepareFixup(buf,UINTPTR_MAX-4095,sizeof buf,init));
    assert(rdPrepareFixup(buf,base,sizeof buf,init));
    for(size_t i=0;i<682;i++){
        uintptr_t actual;
        memcpy(&actual,buf+16384+24*i,8);
        assert(actual==base+24*i);
    }
    int errors[]={0,8,16,681*24,16383};
    for(int offset:errors){
        memset(buf,0,sizeof buf);
        bad=offset;
        assert(!rdPrepareFixup(buf,base,sizeof buf,init));
    }
}
