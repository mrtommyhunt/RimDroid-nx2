#include "registry.h"
#include <assert.h>
int main(void){
    assert(!Rd51Lookup(1));
    assert(!rd51Find(0,"vkNull"));
    assert(!rd51Find(1,"other"));
    for(unsigned i=1;i<=1024;i++)assert(rd51Find(i,"vkTest"));
    assert(!rd51Find(1025,"vkOverflow"));
    assert(!strcmp(Rd51Lookup(1024),"vkTest"));
    assert(!strcmp(rd51Find(1,"vkAlias"),"vkTest"));
}
