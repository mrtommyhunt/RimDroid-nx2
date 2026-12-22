// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdio.h>
#include "input84.h"
typedef struct {int x0,y0,x1,y1;} Map91;
static int valid91(Map91 m){
 return m.x0>=0 && m.y0>=0 && m.x1<=4095 && m.y1<=4095 &&
        m.x1-m.x0>=480 && m.y1-m.y0>=270;
}
static int axis91(int v,int lo,int hi,int inset,int last){
 float p=inset+(float)(v-lo)*(last-2*inset)/(hi-lo);
 return p<=0?0:p>=last?last:(int)(p+0.5f);
}
typedef struct { Map91 map, pending; int phase,chord; } Cal91;
// Consume the two calibration touches including release. Do not click through.
static int calibrate91(Cal91 *s,int chord,int cancel,int touch,int x,int y,Cursor84 *c){
 if(chord && !s->chord && !touch && !c->previous && c->armed && !s->phase)s->phase=1;
 s->chord=chord;
 if(!s->phase)return 0;
 if(cancel)s->phase=5;
 if(s->phase==5){
   if(!cancel&&!touch)s->phase=0;
   return 1;
 }
 if(s->phase==1 && touch){s->pending.x0=x;s->pending.y0=y;s->phase=2;}
 else if(s->phase==2 && !touch)s->phase=3;
 else if(s->phase==3 && touch){s->pending.x1=x;s->pending.y1=y;s->phase=4;}
 else if(s->phase==4 && !touch){
   if(valid91(s->pending)){s->map=s->pending;s->phase=0;c->x=640;c->y=360;return 2;}
   s->phase=1;
 }
 c->x=s->phase<=2?160:1119;c->y=s->phase<=2?90:629;
 return 1;
}
