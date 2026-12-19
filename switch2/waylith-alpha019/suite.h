// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
struct Rd19Policy {
    unsigned selected=0;
    const void* helper=nullptr;
    bool mainSeen=false, nativeSeen=false;
    bool accepts(unsigned id,unsigned token) const {
        if(id!=selected || id>7)return false;
        if(token==0x06000001)return true;
        return token==0x06000002 && (id==0 || id==3 || id==4 || id==5);
    }
    bool dependency(const void* module,unsigned token,bool verified){
        if(selected!=6 || !module || token!=0x06000001 || !verified || (helper && helper!=module))return false;
        helper=module;
        return true;
    }
    bool pass(int hr,unsigned value) const {
        return selected<=7 && mainSeen && !hr && value==42 &&
            (selected!=6 || helper) && (selected!=7 || nativeSeen);
    }
};
