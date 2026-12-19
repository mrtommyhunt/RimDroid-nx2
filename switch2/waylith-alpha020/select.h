// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
template<class E> static int rd20Moves(const E* entries,unsigned count,unsigned offset){
    if(!entries || offset!=32 || !count || count>8)return -1;
    for(unsigned i=0;i+1<count;++i){
        if(entries[i].srcofs!=(E::REGMASK|(i+1)) || entries[i].dstofs!=(E::REGMASK|i))return -1;
    }
    const E& end=entries[count-1];
    return end.srcofs==E::SENTINEL && end.stacksizedelta==0 ? int(count-1) : -1;
}
