// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
struct RdLedger {
    static constexpr size_t limit=2048;
    struct Item {uintptr_t pc; size_t bytes; size_t token; unsigned kind;};
    Item entries[limit]{};
    size_t count=0;
    bool canAdd(uintptr_t pc,size_t n,size_t token,unsigned kind=0) const {
        if(count>=limit || !pc || (pc&3) || n<4 || n>UINTPTR_MAX-pc ||
           (token>>24)!=6 || (!(token&0xffffff) && !(count && (kind==7 || kind==10 || kind==11 || kind==22))) || (!count && token!=0x06000acd))return false;
        if(count && pc<entries[count-1].pc+entries[count-1].bytes)return false;
        return true;
    }
    bool add(uintptr_t pc,size_t n,size_t token,unsigned kind=0){
        if(!canAdd(pc,n,token,kind))return false;
        entries[count++]={pc,n,token,kind};
        return true;
    }
    bool entry(uintptr_t pc) const {
        for(size_t i=0;i<count;++i)if(entries[i].pc==pc)return true;
        return false;
    }
};
