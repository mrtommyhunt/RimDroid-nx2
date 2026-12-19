#include <cstdio>
#include <cstring>
#include <cassert>
#define RD22_TEST
#include "catalog.h"
static bool parse(const char* name,unsigned count=1){
    FILE* f=fopen("catalog-test.tmp","w+");assert(f);
    for(unsigned i=0;i<count;i++)fprintf(f,"%064u 298496 74 %s\n",i,name);
    rewind(f);bool result=rd22Parse(f);fclose(f);return result;
}
int main(){
    assert(!parse("../RimWorld.dll"));
    assert(!parse("RimWorld.dll",2));
    assert(!parse("System.Private.CoreLib.dll"));
    assert(!parse("RimWorld.dll inject"));
    assert(parse("RimWorld.dll"));
}
