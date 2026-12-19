#include <initializer_list>
#include "select.h"
#include <cassert>
struct E {enum:unsigned{REGMASK=0x8000,SENTINEL=0xffff};unsigned srcofs,dstofs,stacksizedelta;};
int main(){
    E e[9]{};
    for(unsigned n=0;n<=7;n++){
        e[n]={E::SENTINEL,0,0};
        assert(rd20Moves(e,n+1,32)==int(n));
        assert(rd20Moves(e,n+1,24)==-1);
        e[n].stacksizedelta=8;
        assert(rd20Moves(e,n+1,32)==-1);
        e[n]={E::REGMASK+n+1,E::REGMASK+n,0};
    }
    assert(rd20Moves(e,9,32)==-1);
    e[1]={E::SENTINEL,0,0};
    for(unsigned bad:{0u,0xc001u,0x8002u,0xffffu}){
        e[0].srcofs=bad;
        assert(rd20Moves(e,2,32)==-1);
    }
}
