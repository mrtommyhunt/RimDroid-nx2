#include "input84.h"
#include <assert.h>
int main(void){
 Cursor84 c={0};
 sample84(&c,0,0,0,0,1,0,0,0,0);assert(!c.previous);
 sample84(&c,0,0,0,0,0,0,0,0,0);
 sample84(&c,500,-200,0,0,0,0,0,0,.05f);assert(c.x==640&&c.y==360);
 sample84(&c,32000,32000,0,0,1,0,0,0,.05f);assert(c.x>640&&c.y<360&&c.previous==1);
 uint64_t v=sample84(&c,0,0,0,0,0,1,100,210,.01f);
 assert((v&65535)==100&&((v>>16)&65535)==210&&(v>>48)==1&&c.previous==1);
 sample84(&c,0,0,0,0,0,1,2000,900,.01f);assert(c.x==1279&&c.y==719);
 sample84(&c,0,0,0,0,0,0,0,0,.01f);assert(!c.previous&&c.x==1279&&c.y==719);
 return 0;
}