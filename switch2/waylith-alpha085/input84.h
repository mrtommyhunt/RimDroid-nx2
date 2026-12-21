// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
typedef struct {float x,y; int initialized,touch,armed;unsigned previous;} Cursor84;
static float axis84(int n){
 float v=(float)n/32768.f;
 if(v<0)return -axis84(-n);
 if(v<=.17f)return 0;
 v=(v-.17f)/.83f;return v*v;
}
static uint64_t sample84(Cursor84 *s,int rx,int ry,int lx,int ly,unsigned buttons,int touch,int tx,int ty,float dt){
 if(!s->initialized){s->initialized=1;s->x=640;s->y=360;}
 if(!buttons&&!touch)s->armed=1;
 if(!s->armed){buttons=0;touch=0;}
 if(dt>.08f)dt=.08f;
 if(dt<0)dt=0;
 if(touch){
   s->x=tx;s->y=ty;buttons=1;
 }else if(s->touch){buttons=0;}
 else{
   s->x+=dt*(860*axis84(rx)+145*axis84(lx));
   s->y-=dt*(860*axis84(ry)+145*axis84(ly));
 }
 if(s->x<0)s->x=0;
 if(s->x>1279)s->x=1279;
 if(s->y<0)s->y=0;
 if(s->y>719)s->y=719;
 s->touch=touch;s->previous=buttons;
 return (uint64_t)(unsigned)s->x|((uint64_t)(unsigned)s->y<<16)|((uint64_t)buttons<<32)|((uint64_t)!!touch<<48);
}
