#include "select54.h"
#include <cassert>
struct E{enum:unsigned{REGMASK=0x8000,SENTINEL=0xffff};unsigned srcofs,dstofs,stacksizedelta;};
int main(){
 E e[34]{};
 for(unsigned n=8;n<=32;n++){
   for(unsigned i=0;i<n;i++)e[i]={i<7?0x8001+i:i-7,i<8?0x8000+i:i-8,0};
   e[n]={E::SENTINEL,0,0};
   assert(rd54Moves(e,n+1,32)==int(n));
   assert(rd54Moves(e,n+1,24)<0);
   for(unsigned i=0;i<n;i++){
     e[i].srcofs^=1;assert(rd54Moves(e,n+1,32)<0);e[i].srcofs^=1;
     e[i].dstofs^=1;assert(rd54Moves(e,n+1,32)<0);e[i].dstofs^=1;
   }
   e[n].stacksizedelta=8;assert(rd54Moves(e,n+1,32)<0);
 }
 assert(rd54Moves(e,34,32)<0 && rd54Moves(e,0,32)<0);
}
