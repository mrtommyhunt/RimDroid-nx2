// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
// Owner-thread-only. Never recycle descriptors or roots during this process.
struct Rd30Registry {
    static constexpr size_t limit=256;
    struct Item { const void *method,*module,*root; };
    Item entries[limit]{};
    size_t count=0;
    bool contains(const void* m,const void* mod) const {
        if(!m || !mod)return false;
        for(size_t i=0;i<count;i++)if(entries[i].method==m)return entries[i].module==mod;
        return false;
    }
    bool add(const void* m,const void* mod,const void* root){
        if(!m || !mod || !root || count>=limit)return false;
        for(size_t i=0;i<count;i++)if(entries[i].method==m || entries[i].root==root)return false;
        entries[count++]={m,mod,root};
        return true;
    }
};
