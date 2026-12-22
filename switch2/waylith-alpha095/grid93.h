// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "cal91.h"
typedef struct {int x,y;} Pt93;
typedef struct {Pt93 p[4];} Grid93;
static Pt93 goal93(int i){return (Pt93){(i&1)?1119:160,(i&2)?629:90};}
static Pt93 initial95(int i){return (Pt93){(i&1)?744:107,(i&2)?659:300};}
static int valid93(Grid93 g){
 for(int i=0;i<4;i++){
  Pt93 p=g.p[i];
  if(p.x<0||p.x>1279||p.y<0||p.y>719)return 0;
  Pt93 l=g.p[i&2],r=g.p[(i&2)+1],u=g.p[i&1],b=g.p[(i&1)+2];
  if((r.x-l.x)*(b.y-u.y)-(r.y-l.y)*(b.x-u.x)<40000)return 0;
 }
 return 1;
}
static int bound93(float v,int max){return v<=0?0:v>=max?max:(int)(v+.5f);}
static Pt93 map93(Grid93 g,int x,int y){
 float u=(x-160)/959.f,v=(y-90)/539.f;
 float w[4]={(1-u)*(1-v),u*(1-v),(1-u)*v,u*v},a=0,b=0;
 for(int i=0;i<4;i++){a+=w[i]*g.p[i].x;b+=w[i]*g.p[i].y;}
 return (Pt93){bound93(a,1279),bound93(b,719)};
}
static unsigned long long wait93(unsigned mode,unsigned long long original){
 const unsigned long long ns[]={50000000,33333333,16666667,0};
 unsigned long long cut=50000000-ns[mode&3];
 return original>cut?original-cut:0;
}
