#include "interop.h"
#include "ledger.h"
#include <cassert>
int main(){
    using namespace rd33;
    int m=1,s=2;
    Scope a{1,&s,&m,0x06000001};
    assert(a.matches(1,&s,&m)&&!a.matches(2,&s,&m)&&!a.matches(1,&m,&s));
    a.token=0x06000000;assert(!a.matches(1,&s,&m));
    const char* f="SteamInternal_SteamAPI_Init";
    assert(allowed("com.rlabrecque.steamworks.net.dll","steam_api",f));
    assert(!allowed("Other.dll","steam_api",f)&&!allowed("Brutal.Vulkan.dll","WaylithNX2","Rd22Surface"));
    uint8_t init[]={0,2,0x11,0x81,0x04,0x12,0xc0,0x01,0x01,0x00,0x18};
    assert(classify(f,init,sizeof init)==Init);
    for(size_t i=0;i<sizeof init;i++)assert(classify(f,init,i)==Unknown);
    uint8_t restart[]={0,1,2,0x11,4};
    assert(classify("SteamAPI_RestartAppIfNecessary",restart,5)==Restart);
    assert(classify("SteamAPI_IsSteamRunning",restart,5)==Unknown);
    RdLedger l;
    assert(!l.add(0x1000,4,0x06000000,22));
    assert(l.add(0x1000,4,0x06000acd,1));
    assert(!l.add(0x1004,4,0x06000000,6));
    assert(l.add(0x1004,4,0x06000000,22));
}
