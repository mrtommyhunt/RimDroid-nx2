#include <assert.h>
enum {VK_SUCCESS=0,VK_SUBOPTIMAL_KHR=1000001003};
#include "policy.h"
int main(void){
 track73(7,100);
 assert(delay73(7,101)==49999999 && !delay73(7,50000101) && !delay73(6,101));
 assert(!defer73(8,VK_SUBOPTIMAL_KHR,0));
 assert(!defer73(7,-1000001004,0));
 assert(!defer73(7,VK_SUBOPTIMAL_KHR,-1));
 assert(!defer73(7,0,0));
 for(int i=0;i<60;i++)assert(defer73(7,VK_SUBOPTIMAL_KHR,VK_SUBOPTIMAL_KHR));
 assert(!defer73(7,VK_SUBOPTIMAL_KHR,0));
 retire73(7);assert(!delay73(7,102));
 track73(8,200);retire73(7);
 assert(defer73(8,VK_SUBOPTIMAL_KHR,0));
 retire73(8);assert(!defer73(8,VK_SUBOPTIMAL_KHR,0));
}