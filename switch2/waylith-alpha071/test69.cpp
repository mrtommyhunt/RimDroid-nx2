#include "delegate69.h"
#include <cassert>
int main(){
    uint8_t s[]={32,1,1,8};
    const char* m="UnityStubs.dll";
    unsigned t=0x06000001;
    using rd69::valid;
    assert(valid(m,t,s,4));
    assert(!valid("RimWorld.dll",t,s,4));
    assert(!valid(nullptr,t,s,4));
    assert(!valid(m,0x06000000,s,4));
    assert(!valid(m,0x02000001,s,4));
    assert(!valid(m,t,nullptr,4));
    assert(!valid(m,t,s,3));
    assert(!valid(m,t,s,257));
    s[0]=0;assert(!valid(m,t,s,4));
    s[0]=32;s[2]=8;assert(!valid(m,t,s,4));
    s[2]=1;s[1]=0;assert(valid(m,t,s,3));assert(!valid(m,t,s,4));
}

