// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdio>
namespace rd56 {
inline bool supported(long bytes){return bytes==298496 || bytes==302080;}
inline long measure(FILE* file){
    if(!file || fseek(file,0,SEEK_END)!=0)return -1;
    long bytes=ftell(file);
    return fseek(file,0,SEEK_SET)==0 ? bytes : -1;
}
}