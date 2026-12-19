// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
struct Rd18Probe {
    const void* module=nullptr;
    bool started=false, mainSeen=false;
    bool bind(const void* m,bool verified){
        if(!started || module || !m || !verified)return false;
        module=m;
        return true;
    }
    bool allow(const void* m,unsigned token){
        if(!started || !module || m!=module || (token!=0x06000001 && token!=0x06000002))return false;
        if(token==0x06000002)mainSeen=true;
        return true;
    }
    bool success(int hr,unsigned result) const {
        return started && module && mainSeen && hr==0 && result==42;
    }
};
