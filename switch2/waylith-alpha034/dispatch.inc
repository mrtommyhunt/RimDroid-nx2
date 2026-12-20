    bool inside=arena.index(pc)<Rd34Pool::limit;
    bool known=false;
    for(size_t i=count;inside && i>0;--i)
        if(ledger.entries[i-1].pc==pc){known=true;break;}
    require(!inside || known,"BLOCKED: unregistered code heap target");
    // All participants are pinned to the startup core by Rd15Gate. Flush each
    // immutable publication once on that core, with a release after the flush.
    static std::atomic<size_t> synced{0};
    size_t seen=synced.load(std::memory_order_acquire);
    if(seen<count){
        for(size_t i=seen;i<count;i++)
            armICacheInvalidate((void*)ledger.entries[i].pc,ledger.entries[i].bytes);
        const size_t total=arena.count.load(std::memory_order_acquire);
        for(size_t i=0;i<total;i++){
            auto& h=arena.heaps[i];
            const size_t used=h.visible.load(std::memory_order_acquire);
            if(used)armICacheInvalidate((void*)h.islands.base,used);
            armICacheInvalidate((void*)h.span.base,16);
        }
        synced.compare_exchange_strong(seen,count,std::memory_order_release);
    }
