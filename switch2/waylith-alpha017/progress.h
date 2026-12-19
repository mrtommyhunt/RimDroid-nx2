// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
struct Rd17Progress {
    unsigned step=0, domain=0;
    bool advance(unsigned next,unsigned id){
        if(next!=step+1 || next>5 || (next==5 ? !id : id!=0))return false;
        domain=id;
        step=next;
        return true;
    }
    bool complete(int result,const void* host,unsigned id) const {
        return step==5 && result==0 && host && domain && domain==id;
    }
};
