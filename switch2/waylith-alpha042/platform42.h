// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd42 {
// Only accept the bounded, straight IL encoding family used by platform initializers.
// Never search for raw opcode bytes inside operands.
template<class Lookup>
inline bool selectLinux(uint8_t* code,unsigned size,Lookup classify){
    if(!code || !size || size>4096)return false;
    unsigned win=0,linuxCalls=0,mac=0,at=0;
    for(unsigned i=0;i<size;){
        unsigned start=i,op=code[i++],n=0;
        if(op<=0x0d || (op>=0x14 && op<=0x1e) || op==0x25 || op==0x26 ||
           op==0x2a || (op>=0x46 && op<=0x6e) || op==0x7a ||
           (op>=0xd1 && op<=0xdc) || op==0xe0) n=0;
        else if((op>=0x0e && op<=0x13) || op==0x1f || (op>=0x2b && op<=0x37) || op==0xde)n=1;
        else if(op==0x20 || op==0x22 || (op>=0x27 && op<=0x29) ||
            (op>=0x38 && op<=0x44) || (op>=0x6f && op<=0x75) ||
            op==0x79 || (op>=0x7b && op<=0x81) || op==0x8c || op==0x8d || op==0xd0 || op==0xdd)n=4;
        else if(op==0x21 || op==0x23)n=8;
        else if(op==0xfe && i<size && code[i]>=1 && code[i]<=5)n=1;
        else return false;
        if(n>size-i)return false;
        if(op==0x28){
            uint32_t token=0;
            memcpy(&token,code+i,4);
            int kind=classify(token);
            if(kind==1)++win;
            if(kind==2){++linuxCalls;at=start;}
            if(kind==3)++mac;
        }
        i+=n;
    }
    if(win!=1 || linuxCalls!=1 || mac!=1)return false;
    code[at]=0x17; // ldc.i4.1 replaces static bool IsLinux(); preserve branch offsets.
    memset(code+at+1,0,4);
    return true;
}
}
