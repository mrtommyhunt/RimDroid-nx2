#include "asset53.h"
#include <assert.h>
int main(void){
 assert(!Rd53Path(NULL));
 assert(!strcmp(Rd53Path("sdmc:/switch/Assets.zip"),"/switch/waylith-alpha030-game/Assets.zip"));
 assert(!strcmp(Rd53Path("/switch/Assets.zip"),"/switch/waylith-alpha030-game/Assets.zip"));
 assert(!strcmp(Rd53Path("/switch/other/Assets.zip"),"/switch/other/Assets.zip"));
 assert(!strcmp(Rd53Path("/switch/Assets.zip.tmp"),"/switch/Assets.zip.tmp"));
}