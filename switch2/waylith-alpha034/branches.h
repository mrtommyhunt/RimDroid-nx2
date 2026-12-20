// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
struct RdBranches {
    static constexpr size_t slots=2048, stride=16, bytes=slots*stride;
    static constexpr size_t poolSlots=131072, poolBytes=poolSlots*stride;
    static bool fits(size_t used,size_t capacity,size_t pending){
        return used<=capacity && !(used%stride) && pending<=slots &&
            pending<=(capacity-used)/stride;
    }
    uintptr_t hot=0, rw=0, pool=0;
    size_t size=0, count=0;
    struct Link { uintptr_t pc, target; uint32_t op; };
    Link links[slots]{};
    static bool reaches(uintptr_t from,uintptr_t to){
        return !((from|to)&3) && (to>=from ? to-from<=0x7fffffc : from-to<=0x8000000);
    }
    bool site(uintptr_t pc,uintptr_t write) const {
        return hot && rw && !(pc&3) && !(write&3) && size>=4 &&
            pc>=hot && pc-hot<=size-4 && write>=rw && write-rw==pc-hot;
    }
    uintptr_t add(uintptr_t pc,uintptr_t write,uintptr_t target,uint32_t op){
        if(!site(pc,write) || !target || (target&3) || count>=slots ||
           !pool || (pool&15) || pool>UINTPTR_MAX-bytes ||
           (op!=0x14000000u && op!=0x94000000u) || reaches(pc,target))return 0;
        uintptr_t stub=pool+count*stride;
        if(!reaches(pc,stub))return 0;
        for(size_t i=0;i<count;++i)if(links[i].pc==pc)return 0;
        links[count++]={pc,target,op};
        return stub;
    }
    bool check(size_t i,uint32_t ins,const void* stub) const {
        if(i>=count || !stub)return false;
        const Link& link=links[i];
        uintptr_t dest=pool+i*stride;
        uint32_t words[2];uintptr_t literal;
        memcpy(words,stub,8);memcpy(&literal,(const char*)stub+8,8);
        return reaches(link.pc,dest) && ins==(link.op|uint32_t(((dest-link.pc)>>2)&0x3ffffff)) &&
            words[0]==0x58000050u && words[1]==0xd61f0200u && literal==link.target;
    }
};
