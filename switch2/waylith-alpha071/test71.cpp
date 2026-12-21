#include "discovery71.h"
#include <cassert>
void basic(){
    char valid[]="<packageId> ludeon.rimworld </packageId>";
    char dlc[]="<packageId>Ludeon.RimWorld.Royalty</packageId>";
    char truncated[]="<packageId>Lu";
    assert(rd71Package(valid) && !rd71Package(dlc) && !rd71Package(truncated));
    assert(!rd71Scan("/missing",stdout));
}
#include <atomic>
static void WaylithStartupTrace(const char* s){puts(s);}
#include "dirs71.inc"
int main(){
    basic();
    int d;
    Rd71Open(&d,"/other/Data",0);
    assert(Rd71Entry(&d,"Core",8)==8);
    Rd71Open(&d,"/switch/waylith-alpha030-game/Data/",0);
    assert(data71[0].load()==&d);
    assert(Rd71Entry(&d,"Other",8)==8);
    Rd71Close(&d);
    assert(!data71[0].load());
}
