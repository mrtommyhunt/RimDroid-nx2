// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd46 {
struct Plan {
    unsigned at[32]{};
    unsigned count=0;
    unsigned unexpected=0;
    bool apply(uint8_t* p,unsigned len){
        count=unexpected=0;
        if(!p || !len || len>8192)return false;
        for(unsigned i=0;i<len;){
            unsigned start=i,op=p[i++],n=0;
            if(op<=13 || (op>=0x14 && op<=0x1e) || op==0x25 || op==0x26 || op==0x2a ||
              (op>=0x46 && op<=0x6e) || op==0x76 || op==0x7a || (op>=0x82 && op<=0x8b) ||
              op==0x8e || (op>=0x90 && op<=0xa2) || (op>=0xb3 && op<=0xba) ||
              op==0xc3 || (op>=0xd1 && op<=0xdc) || op==0xdf || op==0xe0)n=0;
            else if((op>=0xe && op<=0x13) || op==0x1f || (op>=0x2b && op<=0x37) || op==0xde)n=1;
            else if(op==0x20 || op==0x22 || (op>=0x27 && op<=0x29) ||
               (op>=0x38 && op<=0x44) || (op>=0x6f && op<=0x75) ||
               (op>=0x79 && op<=0x81) || op==0x8c || op==0x8d || op==0x8f ||
               (op>=0xa3 && op<=0xa5) || op==0xd0 || op==0xdd)n=4;
            else if(op==0x21 || op==0x23)n=8;
            else if(op==0x45){
                if(len-i<4)return false;
                uint32_t cases;memcpy(&cases,p+i,4);
                if(cases>(len-i-4)/4)return false;
                n=4+4*cases;
            }else if(op==0xfe && i<len){
                unsigned ext=p[i++];
                if(ext<=5 || ext==0x11 || ext==0x1a)n=0;
                else if(ext==6 || ext==7 || ext==0x15 || ext==0x1c)n=4;
                else if(ext>=9 && ext<=14)n=2;
                else {unexpected=0xfe00|ext;return false;}
            }else {unexpected=op;return false;}
            if(n>len-i)return false;
            i+=n;
            if(op==0x28 && !memcmp(p+start+1,"\xc9\x20\x00\x06",4)){
                if(count>=32 || i==len)return false;
                unsigned next=p[i];
                if(next!=0x7d && next!=0x26 && next!=0xa2){unexpected=next;return false;}
                at[count++]=start;
            }
        }
        if(!count || p[len-1]!=0x2a)return false;
        // Preserve instruction offsets and stack effect, including the receiver below the arguments.
        for(unsigned j=0;j<count;j++){
            const uint8_t absent[]={0x26,0x26,0x14,0,0};
            memcpy(p+at[j],absent,sizeof absent);
        }
        return true;
    }
};
}
