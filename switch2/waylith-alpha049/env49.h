// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
namespace rd49 {
inline bool eq(const char* a,const char* b){return a && b && !strcmp(a,b);}
inline bool owner(const char* image,unsigned token,const char* lib,const char* name){
    return token==0x06001968 && eq(image,"Waylith.dll") && eq(lib,"libc") && eq(name,"setenv");
}
inline bool signature(const uint8_t* s,unsigned n){
    if(!s || n<6 || s[0]!=0 || s[1]!=3 || (s[2]!=8 && s[2]!=1))return false;
    unsigned i=3;
    for(unsigned k=0;k<2;++k){
        if(i>=n)return false;
        unsigned arg=s[i++];
        if(arg==15){
            if(i>=n || (s[i]!=4 && s[i]!=5 && s[i]!=1))return false;
            ++i;
        }else if(arg!=14 && arg!=24 && arg!=25)return false;
    }
    return i+1==n && (s[i]==8 || s[i]==9 || s[i]==2);
}
inline bool allow(const char* image,const char* target,bool shared,unsigned token,const char* lib,const char* name,const uint8_t* sig,unsigned len){
    return owner(image,token,lib,name) && eq(target,shared?"com.rlabrecque.steamworks.net.dll":"Waylith.dll") &&
        signature(sig,len);
}
inline int apply(const char* key,const char* value,int overwrite){
    if(!key || !*key || !value || strchr(key,'=')){errno=EINVAL;return -1;}
    return setenv(key,value,overwrite!=0);
}
}
