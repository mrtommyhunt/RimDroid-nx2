// SPDX-License-Identifier: GPL-3.0-or-later
#include "env49.h"
#include <cassert>
int main(){
    const char* image="Waylith.dll";
    const char* target="com.rlabrecque.steamworks.net.dll";
    uint8_t s[]={0,3,8,14,14,8},p[]={0,3,8,15,5,15,5,8};
    assert(rd49::allow(image,target,true,0x06001968,"libc","setenv",s,sizeof s));
    assert(rd49::allow(image,image,false,0x06001968,"libc","setenv",p,sizeof p));
    assert(!rd49::allow(image,"Other",true,0x06001968,"libc","setenv",s,sizeof s));
    assert(!rd49::owner(image,0x06001967,"libc","setenv"));
    assert(!rd49::owner(image,0x06001968,"libc","unsetenv"));
    assert(!rd49::owner("Other",0x06001968,"libc","setenv"));
    for(unsigned n=0;n<sizeof p;n++)assert(!rd49::signature(p,n));
    s[3]=16;assert(!rd49::signature(s,sizeof s));
    const char* k="WAYLITH_ALPHA049_TEST";
    assert(rd49::apply(k,"one",1)==0);
    assert(rd49::apply(k,"two",0)==0 && rd49::eq(getenv(k),"one"));
    assert(rd49::apply(k,"two",1)==0 && rd49::eq(getenv(k),"two"));
    assert(rd49::apply("invalid=key","x",1)==-1 && errno==EINVAL);
    assert(rd49::apply(nullptr,"x",1)==-1 && errno==EINVAL);
    assert(rd49::apply(k,nullptr,1)==-1 && errno==EINVAL);
    unsetenv(k);
}
