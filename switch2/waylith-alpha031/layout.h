// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
namespace rd31 {
constexpr size_t page=4096, limit=128;
inline bool fits(size_t start,size_t bytes,size_t end){
    return start<=end && bytes<=end-start;
}
inline bool valid(size_t header,size_t code,size_t total){
    return header && header<=64 && !(header%8) && code && !(code%4) && code<=total && total<=page;
}
struct Owned {
    void* entries[limit]{};
    size_t count=0;
    void* pending=nullptr;
    bool has(const void* p)const{
        if(!p)return false;
        if(p==pending)return true;
        for(size_t i=0;i<count;i++)if(entries[i]==p)return true;
        return false;
    }
    bool begin(void* p){
        if(!p||pending||count==limit||has(p))return false;
        pending=p;return true;
    }
    bool finish(void* p,bool published){
        if(!p||p!=pending)return false;
        if(published)entries[count++]=p;
        pending=nullptr;return true;
    }
};
}
