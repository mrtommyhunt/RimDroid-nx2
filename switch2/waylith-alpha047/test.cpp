// SPDX-License-Identifier: GPL-3.0-or-later
#include "console47.h"
#include <cassert>
int main(){
    using namespace rd47;
    uint8_t sig[]={0,1,1,18,48};
    auto match=[&](const uint8_t* code,unsigned n){return check(0x06000050,"add_CancelKeyPress",sig,5,code,n);};
    assert(match(add,sizeof add)==1);
    assert(check(0x06000051,"remove_CancelKeyPress",sig,5,removeBody,sizeof removeBody)==2);
    assert(!match(removeBody,sizeof removeBody));
    uint8_t body[sizeof add];
    for(unsigned i=0;i<sizeof add;++i){
        memcpy(body,add,sizeof add);body[i]^=1;
        assert(!match(body,sizeof body) && !match(add,i));
    }
    sig[2]=8;assert(!match(add,sizeof add));
    prepare(body);
    const uint8_t call[]={40,60,0,0,10},blank[]={38,38,20,0,0};
    for(unsigned i=0;i<sizeof add;i++){
        if(i==first || i==second){
            assert(!memcmp(add+i,call,5) && !memcmp(body+i,blank,5));
            i+=4;
        }else assert(body[i]==add[i]);
    }
}
