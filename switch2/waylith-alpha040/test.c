// SPDX-License-Identifier: GPL-3.0-or-later
#include <assert.h>
#include "decoder.h"
static int status=-1;
void Rd40Released(void){status=2;}
void Rd39Display(int ok){status=ok;}
void WaylithStartupTrace(const char* s){puts(s);}
int main(void){
    unsigned char png[]={137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,1,0,0,0,1,8,6,0,0,0,31,21,196,137,0,0,0,13,73,68,65,84,120,156,99,16,20,215,250,15,0,1,225,1,82,101,3,56,14,0,0,0,0,73,69,78,68,174,66,96,130};
    int w=0,h=0,c=0;
    assert(rd39Import("stbi_load_from_memory")== (const void*)rd39Load);
    assert(rd39Import("stbi_image_free")== (const void*)rd39Free);
    assert(!rd39Import("unknown"));
    unsigned char* p=rd39Load(png,sizeof png,&w,&h,&c,4);
    assert(p && status==1 && w==1 && h==1 && c==4);
    assert(p[0]==17 && p[1]==23 && p[2]==42 && p[3]==255);
    rd39Free(p);
    assert(status==2);
    assert(!rd39Load(png,4,&w,&h,&c,4) && status==0);
    assert(!rd39Load(png,sizeof png,&w,&h,&c,5));
    assert(!rd39Load(NULL,0,&w,&h,&c,0));
}

