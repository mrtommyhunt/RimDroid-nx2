#include <assert.h>
#include <sys/stat.h>
#define rename fakeRename
#include <stdio.h>
#undef rename
static int fakeRenameImpl(const char* a,const char* b);
#define rename fakeRenameImpl
#include "cache80.h"
#undef rename
static int fakeRenameImpl(const char* a,const char* b){errno=EEXIST;return -1;}
static void put(const char* p,const char* v){FILE* f=fopen(p,"wb");assert(f);fputs(v,f);fclose(f);}
int main(void){
 const char* dst="sdmc:/switch/waylith-alpha030-game/UserData/TextureCache/installs/6a2306a62c7d5dce";
 char src[256];snprintf(src,sizeof src,"%s.ozt3tyh3.dv2.tmp",dst);
 put(dst,"one");put(src,"two");
 assert(rename80(src,dst)==-1&&errno==EEXIST&&access(src,F_OK)==0);
 put(src,"one");assert(!sameMarker80(src,"/switch/other"));
 assert(rename80(src,dst)==0&&access(src,F_OK)!=0&&access(dst,F_OK)==0);
}