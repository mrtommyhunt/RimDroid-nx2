#include "policy52.h"
#include <cassert>
int main(){
 uint8_t sig[]={0,0,1};
 auto match=[&](bool missing,const char* cls){return rd52::profiler(missing,0x0600050d,"Waylith.Profiling",cls,"Shutdown",sig,3);};
 assert(match(true,"ProfilerWorker") && !match(false,"ProfilerWorker") && !match(true,"Engine"));
 sig[2]=8;assert(!match(true,"ProfilerWorker"));
 uint8_t il[]={40,1,0,0,0,44,6,40,2,0,0,0,42,40,3,0,0,0,42};
 auto kind=[](uint32_t t){return t;};
 for(unsigned i=0;i<19;i++)assert(!rd52::portable(il,i,kind));
 il[6]=5;assert(!rd52::portable(il,19,kind));il[6]=6;
 il[14]=4;assert(!rd52::portable(il,19,kind));il[14]=3;
 assert(rd52::portable(il,19,kind) && il[1]==3 && il[5]==42);
}
