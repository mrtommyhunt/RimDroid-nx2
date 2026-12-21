#include "font59.h"
#include <cassert>
int main(){
 const char *game="RimWorld.dll",*stub="com.rlabrecque.steamworks.net.dll",*lib="imgui_freetype",*fn="GetFontLoader";
 unsigned tok=0x060002fb;
 uint8_t s[]={0,0,15,17,0x84,0x15};
 assert(rd59::allow(game,stub,true,tok,lib,fn,s,6));
 assert(rd59::allow(game,game,false,tok,lib,fn,s,6));
 assert(!rd59::allow(stub,game,false,tok,lib,fn,s,6));
 assert(!rd59::allow(game,game,true,tok,lib,fn,s,6));
 assert(!rd59::allow(game,stub,true,tok+1,lib,fn,s,6));
 assert(!rd59::allow(game,stub,true,tok,"imgui",fn,s,6));
 assert(!rd59::allow(game,stub,true,tok,lib,"Other",s,6));
 for(unsigned i=0;i<6;i++)assert(!rd59::signature(s,i));
 assert(!rd59::signature(nullptr,3));
 s[5]=3;assert(!rd59::signature(s,6));
 s[4]=5;assert(rd59::signature(s,5));
 s[3]=1;assert(rd59::signature(s,4));
 s[2]=24;assert(rd59::signature(s,3));
 s[1]=1;assert(!rd59::signature(s,3));
 s[1]=0;s[0]=32;assert(!rd59::signature(s,3));
}