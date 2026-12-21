// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>
namespace rd66 {
inline bool eligible(bool silent,bool compare,const char* image,const char* type,const char* name,
                     unsigned token,const uint8_t* sig,unsigned len,unsigned size,unsigned eh){
    if(!silent || compare || !image || !type || !name || !sig || len<4 ||
       !size || size>512 || eh || token!=0x0600003f ||
       strcmp(image,"RimWorld") || strcmp(type,"Bootstrap") || strcmp(name,"RegisterAudioMixerGroup"))
        return false;
    // Catalog-checked metadata. Ordinary void methods only, no ref/out parameters.
    if((sig[0]!=0 && sig[0]!=0x20) || !sig[1] || sig[1]>10 || sig[2]!=1)return false;
    unsigned pos=3;
    for(unsigned i=0;i<sig[1];++i){
        if(pos>=len)return false;
        unsigned tag=sig[pos++];
        if(tag>=2 && tag<=14)continue;
        if((tag!=17 && tag!=18) || pos>=len)return false;
        unsigned b=sig[pos++];
        if(b>=224)return false;
        unsigned more=b<128?0:b<192?1:3;
        if(more>len-pos)return false;
        unsigned id=b&(more==0?127:more==1?63:31);
        while(more--)id=(id<<8)|sig[pos++];
        if(id<4 || (id&3)==3)return false;
    }
    return pos==len;
}
}

