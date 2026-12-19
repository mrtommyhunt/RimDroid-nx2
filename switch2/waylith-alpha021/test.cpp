#include "inspect.h"
#include <cassert>
int main(int argc,char** argv){
    assert(argc==2);
    FILE* f=fopen(argv[1],"rb");assert(f);
    unsigned char b[16384];size_t n=fread(b,1,sizeof b,f);fclose(f);
    rd21::Image img{b,n};assert(img.inspect(stdout,".",false));
    assert(!rd21::scan(stdout,"/no-such-directory"));
    for(size_t i=0;i<128;i++){rd21::Image shortFile{b,i};assert(!shortFile.inspect(stdout,".",false));}
    b[0]=0;assert(!img.inspect(stdout,".",false));
}
