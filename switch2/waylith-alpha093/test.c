#include "grid93.h"
#include <assert.h>
int main(void){
 Grid93 g;
 for(int i=0;i<4;i++)g.p[i]=goal93(i);
 assert(valid93(g));
 for(int x=0;x<1280;x++)for(int y=0;y<720;y++){
    Pt93 p=map93(g,x,y);assert(p.x==x&&p.y==y);
 }
 g.p[1]=(Pt93){940,172};assert(valid93(g));
 assert(map93(g,1119,90).x==940 && map93(g,1119,90).y==172);
 assert(map93(g,160,629).x==160 && map93(g,160,629).y==629);
 g.p[1]=g.p[2];assert(!valid93(g));
 assert(wait93(0,42000000)==42000000 && wait93(1,42000000)==25333333);
 assert(wait93(2,42000000)==8666667 && !wait93(3,42000000) && !wait93(2,1));
}