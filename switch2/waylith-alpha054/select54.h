// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
template<class E> static int rd54Moves(const E* e,unsigned count,unsigned offset){
    if(!e || offset!=32 || count<9 || count>33)return -1;
    const auto& end=e[count-1];
    if(end.srcofs!=E::SENTINEL || end.stacksizedelta!=0)return -1;
    for(unsigned i=0;i<count-1;i++){
        unsigned src=i<7 ? (E::REGMASK|(i+1)) : i-7;
        unsigned dst=i<8 ? (E::REGMASK|i) : i-8;
        if(e[i].srcofs!=src || e[i].dstofs!=dst)return -1;
    }
    return int(count-1);
}
