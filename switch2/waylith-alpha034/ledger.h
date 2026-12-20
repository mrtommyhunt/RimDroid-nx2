// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include "heaps.h"
#include <stddef.h>
struct RdLedger {
    static constexpr size_t limit=32768;
    struct Item {uintptr_t pc; size_t bytes; size_t token; unsigned kind;};
    Item entries[limit]{};
    size_t count=0;
    uintptr_t lastEnd[Rd34Pool::limit]{};
    const Rd34Pool* pool=nullptr;
    bool canAdd(uintptr_t pc,size_t n,size_t token,unsigned kind=0) const {
        if(count>=limit || !pc || (pc&3) || n<4 || n>UINTPTR_MAX-pc ||
           (token>>24)!=6 || (!(token&0xffffff) && !(count && (kind==7 || kind==10 || kind==11 || kind==22))) || (!count && token!=0x06000acd))return false;
        if(!pool)return false;
        size_t i=pool->index(pc);
        if(i>=Rd34Pool::limit || i!=pool->selected || pc<lastEnd[i] ||
           !pool->heaps[i].span.fits(pc,n,pool->heaps[i].span.end))return false;
        return true;
    }
    bool add(uintptr_t pc,size_t n,size_t token,unsigned kind=0){
        if(!canAdd(pc,n,token,kind))return false;
        lastEnd[pool->selected]=pc+n;
        entries[count++]={pc,n,token,kind};
        return true;
    }
    bool entry(uintptr_t pc) const {
        for(size_t i=0;i<count;++i)if(entries[i].pc==pc)return true;
        return false;
    }
};
