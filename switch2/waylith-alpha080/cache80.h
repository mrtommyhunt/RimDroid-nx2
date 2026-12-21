// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
static int sameMarker80(const char* src,const char* dst){
    const char* prefix="/switch/waylith-alpha030-game/UserData/TextureCache/installs/";
    if(!src||!dst)return 0;
    const char* path=!strncmp(dst,"sdmc:",5)?dst+5:dst;
    if(strncmp(path,prefix,strlen(prefix)))return 0;
    const char* key=path+strlen(prefix);
    if(strlen(key)!=16||strspn(key,"0123456789abcdef")!=16)return 0;
    size_t n=strlen(dst);
    if(strncmp(src,dst,n)||src[n]!='.')return 0;
    const char* tail=src+n+1;
    if(strlen(tail)!=16||tail[8]!='.'||strcmp(tail+12,".tmp")||
       strspn(tail,"abcdefghijklmnopqrstuvwxyz0123456789")!=8||
       strspn(tail+9,"abcdefghijklmnopqrstuvwxyz0123456789")!=3)return 0;
    FILE* a=fopen(src,"rb");if(!a)return 0;
    FILE* b=fopen(dst,"rb");if(!b){fclose(a);return 0;}
    unsigned char x[256],y[256];int equal=0;
    for(unsigned i=0;i<257;i++){
        size_t k=fread(x,1,sizeof x,a);
        if(k!=fread(y,1,sizeof y,b)||ferror(a)||ferror(b)||memcmp(x,y,k))break;
        if(k<sizeof x){equal=feof(a)&&feof(b);break;}
    }
    fclose(a);fclose(b);
    return equal;
}
static int rename80(const char* src,const char* dst){
    int rc=rename(src,dst);
    if(!rc||errno!=EEXIST)return rc;
    int saved=errno;
    if(sameMarker80(src,dst)&&unlink(src)==0)return 0;
    errno=saved;return rc;
}