// SPDX-License-Identifier: GPL-3.0-or-later
#include <string.h>
#include <errno.h>
static const char* root72(const char* p,char* buf,size_t cap){
    if(!p)return p;
    const char* s=p;
    if(!strncmp(s,"/sdmc:",6))s++;
    if(!strncmp(s,"sdmc:",5))s+=5;
    if(strncmp(s,"/switch/",8))return p;
    s+=8;
    if((strncmp(s,"Data",4)&&strncmp(s,"Mods",4))||(s[4]&&s[4]!='/'))return p;
    for(const char* q=s;*q;){
        size_t n=strcspn(q,"/");
        if(n==2&&q[0]=='.'&&q[1]=='.'){errno=EINVAL;return NULL;}
        q+=n;if(*q)q++;
    }
    const char* base=p[0]=='/' && p[1]=='s' && p[2]=='w' ? "/switch/waylith-alpha030-game/" : "sdmc:/switch/waylith-alpha030-game/";
    size_t b=strlen(base),n=strlen(s);
    if(b>=cap||n>=cap-b){errno=ENAMETOOLONG;return NULL;}
    memcpy(buf,base,b);memcpy(buf+b,s,n+1);return buf;
}
