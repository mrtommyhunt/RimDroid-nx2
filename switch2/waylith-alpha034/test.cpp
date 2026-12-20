// SPDX-License-Identifier: GPL-3.0-or-later
#include "ledger.h"
#include <cassert>
#include <cstdio>
#include <thread>
static RdLedger book;
static Rd34Pool pool;
static std::atomic<size_t> ready{0};
int main(){
    book.pool=&pool;
    constexpr size_t n=Rd34Pool::codeBytes;
    constexpr uintptr_t bases[]={0x30000000,0x10000000,0x50000000,0x20000000};
    assert(!pool.install(0,n)&&!pool.install(0x1234,n)&&!pool.install(0x1000,n+1));
    assert(!pool.install(UINTPTR_MAX-4095,n));
    for(size_t i=0;i<4;i++){
        auto b=bases[i];
        assert(pool.install(b,n)&&pool.index(b)==i);
        assert(!pool.install(b+n,n)&&!pool.install(b-4096,n));
        assert(!pool.separate(b-8,16)&&!pool.separate(b+n,8));
        assert(pool.index(b+Rd34Pool::extent)==Rd34Pool::limit);
        auto& h=pool.current();
        assert(!pool.select(b,16)&&!h.span.extend(b+4096,4096));
        assert(h.span.extend(b,4096)&&h.span.extend(b+4096,n-4096));
        assert(!h.span.extend(b+n,4096));
        h.span.end=16;
        assert(!pool.select(b,16)&&!pool.select(b+n-4,8)&&!pool.select(b+n,16));
        assert(RdBranches::reaches(b,h.islands.base+h.islands.capacity-16));
        assert(RdBranches::fits(h.islands.capacity-16,h.islands.capacity,1));
        assert(!RdBranches::fits(h.islands.capacity,h.islands.capacity,1));
    }
    assert(!pool.install(0x60000000,n));
    std::thread reader([]{
        size_t pos=0;
        while(pos<RdLedger::limit){
            size_t visible=ready.load(std::memory_order_acquire);
            for(;pos<visible;pos++){
                auto e=book.entries[pos];
                assert(pool.index(e.pc)==pos%4 && e.bytes==64);
            }
            std::this_thread::yield();
        }
    });
    for(size_t i=0;i<RdLedger::limit;i++){
        size_t id=i%4;
        uintptr_t base=bases[id]+16+(i/4)*256;
        assert(pool.select(base,256));
        auto& h=pool.current();
        assert(!book.canAdd(base+8,64,0x06000acd,1));
        h.span.end+=256;
        assert(!book.canAdd(base+8,64,0x06000000,6));
        assert(book.add(base+8,64,i?0x06000001:0x06000acd,1));
        assert(!book.canAdd(base+8,64,0x06000001,1));
        assert(!pool.select(base,256));
        ready.store(i+1,std::memory_order_release);
    }
    reader.join();
    assert(!book.add(bases[3]+n-128,64,0x06000001,1));
    puts("Alpha034 four heaps and 32768 publications verified");
}
