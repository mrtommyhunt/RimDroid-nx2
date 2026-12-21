#include "root72.h"
#include <assert.h>
int main(void){
 char b[512];
 assert(!strcmp(root72("sdmc:/switch/Data/Core/About/About.xml",b,sizeof b),"sdmc:/switch/waylith-alpha030-game/Data/Core/About/About.xml"));
 assert(!strcmp(root72("/switch/Mods",b,sizeof b),"/switch/waylith-alpha030-game/Mods"));
 assert(!strcmp(root72("/sdmc:/switch/Data",b,sizeof b),"sdmc:/switch/waylith-alpha030-game/Data"));
 const char* a[]={"/switch/Database","/switch/Mods2","/switch/waylith-alpha030-game/Data","/switch/UserData","/switch/Assets.zip"};
 for(int i=0;i<5;i++)assert(root72(a[i],b,sizeof b)==a[i]);
 assert(!root72("/switch/Data/../x",b,sizeof b));
 assert(!root72("/switch/Data",b,3));
}