// SPDX-License-Identifier: GPL-3.0-or-later
#include "signal45.h"
#include <cassert>
#include <cstring>
template<unsigned N> void check(const uint8_t (&p)[N],bool token){
    unsigned i=0,depth=0,peak=0,reads=0;
    while(i<N){
        auto op=p[i++];
        if(op==0x14){assert(token && depth==0);depth++;}
        else if(op==0x26){assert(depth);depth--;}
        else if(op==0x2a){assert(i==N && depth==1 && reads==2 && peak==2);return;}
        else{
            assert(N-i>=4);
            uint32_t id;memcpy(&id,p+i,4);i+=4;
            if(op==0x28){assert(id==0x060000d3 && depth==reads);reads++;depth++;}
            else{assert(op==0x73 && id==(token?0x06007afeu:0x06007b01u) && depth==unsigned(token));depth=1;}
        }
        if(depth>peak)peak=depth;
    }
    assert(false);
}
int main(){check(rd45::tokenBody,true);check(rd45::defaultBody,false);}
