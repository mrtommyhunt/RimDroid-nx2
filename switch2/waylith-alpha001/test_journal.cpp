#include "source/alpha_journal.h"
#include <cassert>
int main(){
 const char* path="alpha-host-test.log";remove(path);
 FILE* f=alphaOpen(path,"host test only");assert(f);assert(alphaStage(f,"simulated interruption"));assert(fclose(f)==0);
 f=alphaOpen(path,"recover");assert(f);assert(alphaStage(f,"clean stage"));assert(alphaEnd(f,"clean exit"));
 f=fopen(path,"r");assert(f);char stage[128];assert(!alphaPrevious(f,stage,sizeof stage));rewind(f);
 char line[512];bool recovered=false;while(fgets(line,sizeof line,f))if(strstr(line,"last durable stage=simulated interruption"))recovered=true;
 fclose(f);assert(recovered);remove(path);puts("HOST ONLY: interrupted checkpoint recovery and clean marker PASS");
}
