// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
#include <stdint.h>
struct Queue77 {
    std::atomic<uint32_t> next{0}, serving{0};
    uint32_t join(){return next.fetch_add(1,std::memory_order_relaxed);}
    uint32_t current()const{return serving.load(std::memory_order_acquire);}
    void advance(){serving.fetch_add(1,std::memory_order_release);}
};
struct Watch77 {
    Watch77(uint32_t head,uint64_t start):observed(head),since(start){}
    uint32_t observed;
    uint64_t since;
    unsigned polls=0;
    bool warned=false;
    bool stalled(uint32_t head,uint64_t now){
        if(head!=observed){observed=head;since=now;polls=0;warned=false;return false;}
        return ++polls>=300000 || (now && since && now>=since && now-since>=30000);
    }
};
