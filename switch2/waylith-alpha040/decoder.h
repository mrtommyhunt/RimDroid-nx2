// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdio.h>
#include <string.h>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_SIMD
#define STBI_NO_THREAD_LOCALS
#define STBI_MAX_DIMENSIONS 8192
#include "stb_image.h"

extern void WaylithStartupTrace(const char*);
extern void Rd39Display(int);
static unsigned char* rd39Load(const unsigned char* bytes,int len,int* x,int* y,int* comp,int req){
    char msg[180];
    snprintf(msg,sizeof msg,"Alpha039 STB decode begin bytes=%d requested=%d",len,req);
    WaylithStartupTrace(msg);
    int w=0,h=0,c=0;
    if(!bytes || len<=0 || !x || !y || req<0 || req>4 ||
       !stbi_info_from_memory(bytes,len,&w,&h,&c) || w<=0 || h<=0 ||
       w>8192 || h>8192 || (long long)w*h>16777216){
        WaylithStartupTrace("Alpha039 STB rejected input or dimensions");
        Rd39Display(0);
        return NULL;
    }
    unsigned char* result=stbi_load_from_memory(bytes,len,&w,&h,&c,req);
    if(!result){
        WaylithStartupTrace("Alpha039 STB decode failed");
        Rd39Display(0);
        return NULL;
    }
    *x=w;*y=h;if(comp)*comp=c;
    snprintf(msg,sizeof msg,"Alpha039 STB decoded %dx%d source=%d output=%d",w,h,c,req?req:c);
    WaylithStartupTrace(msg);
    Rd39Display(1);
    return result;
}
static void rd39Free(void* data){
    stbi_image_free(data);
    extern void Rd40Released(void);
    WaylithStartupTrace("Alpha040 STB image released");
    Rd40Released();
}
static const void* rd39Import(const char* name){
    if(!strcmp(name,"stbi_load_from_memory"))return (const void*)rd39Load;
    if(!strcmp(name,"stbi_image_free"))return (const void*)rd39Free;
    if(!strcmp(name,"stbi_info_from_memory"))return (const void*)stbi_info_from_memory;
    if(!strcmp(name,"stbi_failure_reason"))return (const void*)stbi_failure_reason;
    char msg[160];
    snprintf(msg,sizeof msg,"Alpha039 unresolved STB import %.100s",name);
    WaylithStartupTrace(msg);
    return NULL;
}

