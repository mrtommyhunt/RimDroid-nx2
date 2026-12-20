#include "size56.h"
#include <cassert>
#include <initializer_list>
int main(){
    for(long n=0;n<=1048576;n++)assert(rd56::supported(n)==(n==298496||n==302080));
    assert(!rd56::supported(-1) && rd56::measure(nullptr)==-1);
    FILE* f=tmpfile();assert(f);
    for(long size: {298495L,298496L,298497L,302079L,302080L,302081L}){
        assert(fseek(f,size-1,SEEK_SET)==0 && fputc(1,f)!=EOF);
        assert(rd56::measure(f)==size && ftell(f)==0);
    }
    fclose(f);
}