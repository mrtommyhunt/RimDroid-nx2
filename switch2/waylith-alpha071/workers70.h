// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <stdint.h>
struct Rd32Workers {
    static constexpr unsigned capacity=32;
    std::atomic<uint32_t> items[capacity]{};
    bool has(uint32_t id) const {
        if(!id)return false;
        for(auto& v:items)if(v.load(std::memory_order_acquire)==id)return true;
        return false;
    }
    // Adds and removals serialized by the host. Readers consume only handle IDs.
    bool add(uint32_t id){
        if(!id||has(id))return false;
        for(auto& v:items)if(!v.load()){v.store(id,std::memory_order_release);return true;}
        return false;
    }
    bool remove(uint32_t id){
        if(!id)return false;
        for(auto& v:items)if(v.load()==id){v.store(0,std::memory_order_release);return true;}
        return false;
    }
    unsigned count() const {
        unsigned n=0;for(auto& v:items)n+=v.load()!=0;
        return n;
    }
};
struct Rd32Writer {
    std::atomic<uint32_t> owner{0};
    bool take(uint32_t id){
        uint32_t empty=0;
        return id && owner.compare_exchange_strong(empty,id,std::memory_order_acquire);
    }
    bool drop(uint32_t id){
        return id && owner.compare_exchange_strong(id,0,std::memory_order_release);
    }
    bool mine(uint32_t id)const{return id && owner.load(std::memory_order_acquire)==id;}
};

