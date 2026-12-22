#include <assert.h>
#include "cal91.h"
int main(void){
 Cal91 s={0};Cursor84 c={0};
 sample84(&c,0,0,0,0,0,0,0,0,0);
 assert(!valid91(s.map));
 assert(calibrate91(&s,1,0,0,0,0,&c)==1 && c.x==160);
 assert(calibrate91(&s,0,0,1,240,135,&c)==1);
 assert(calibrate91(&s,0,0,0,0,0,&c)==1 && c.y==629);
 assert(calibrate91(&s,0,0,1,1679,944,&c)==1);
 assert(calibrate91(&s,0,0,0,0,0,&c)==2 && !s.phase);
 assert(axis91(240,240,1679,160,1279)==160);
 assert(axis91(1679,240,1679,160,1279)==1119);
 assert(axis91(0,240,1679,160,1279)==0);
 assert(axis91(1079,135,944,90,719)==719);
 assert(!valid91((Map91){400,100,200,600}));
 calibrate91(&s,1,0,0,0,0,&c);calibrate91(&s,0,1,0,0,0,&c);
 calibrate91(&s,0,0,0,0,0,&c);assert(!s.phase && s.map.x0==240);
}