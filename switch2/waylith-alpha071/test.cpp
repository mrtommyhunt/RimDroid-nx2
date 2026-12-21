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

 uint8_t a[]={0,2,1,15,17,0x81,0x6c,15,17,0x81,0xa4};
 const char *ui="Brutal.ImGui.dll", *set="ImFontAtlas_SetFontLoader";
 auto valid=[&](){return rd59::allow(ui,stub,true,0x06001202,"imgui",set,a,sizeof a);};
 {
    uint8_t ctx[]={0,1,1,15,17,0x81,0xac};
    auto check=[&](const char* o,const char* st,bool shared,unsigned tok,const char* l,const char* name,const uint8_t* sig,unsigned len){
        return rd59::allow(o,st,shared,tok,l,name,sig,len);
    };
    const char* op="SetCurrentContext";
    unsigned id=0x060012d4;
    assert(check(ui,stub,true,id,"imgui",op,ctx,7));
    for(auto& b:ctx){b^=1;assert(!check(ui,stub,true,id,"imgui",op,ctx,7));b^=1;}
    for(unsigned n=0;n<=8;++n)if(n!=7)assert(!check(ui,stub,true,id,"imgui",op,ctx,n));
    assert(!check(ui,stub,true,id,"imgui",op,nullptr,7));
    assert(!check(ui,stub,false,id,"imgui",op,ctx,7));
    assert(!check(game,stub,true,id,"imgui",op,ctx,7));
    assert(!check(ui,game,true,id,"imgui",op,ctx,7));
    assert(!check(ui,stub,true,id+1,"imgui",op,ctx,7));
    assert(!check(ui,stub,true,id,lib,op,ctx,7));
    assert(!check(ui,stub,true,id,"imgui","DestroyContext",ctx,7));
 }
 assert(valid());
 for(auto& v:a){v^=1;assert(!valid());v^=1;}
 assert(rd59::allow(ui,ui,false,0x06001202,"imgui",set,a,11));
 assert(!rd59::allow(game,stub,true,0x06001202,"imgui",set,a,11));
 assert(!rd59::allow(ui,game,true,0x06001202,"imgui",set,a,11));
 assert(!rd59::allow(ui,stub,true,0x06001203,"imgui",set,a,11));
 assert(!rd59::allow(ui,stub,true,0x06001202,lib,set,a,11));
 assert(!rd59::allow(ui,stub,true,0x06001202,"imgui",fn,a,11));
 assert(!rd59::allow(ui,stub,true,0x06001202,"imgui",set,a,10));
 assert(!rd59::allow(ui,stub,true,0x06001202,"imgui",set,nullptr,11));

 uint8_t m[]={0,1,15,1,25};
 auto check=[&](){return rd59::allow(ui,stub,true,0x0600129d,"imgui","MemAlloc",m,5);};
 assert(check());
 for(auto& v:m){v^=1;assert(!check());v^=1;}
 assert(!rd59::allow(ui,stub,true,0x0600129d,"imgui","MemFree",m,5));
 assert(!rd59::allow(ui,stub,true,0x0600129d,lib,"MemAlloc",m,5));
 assert(!rd59::allow(ui,stub,true,0x0600129e,"imgui","MemAlloc",m,5));
 assert(!rd59::allow(game,stub,true,0x0600129d,"imgui","MemAlloc",m,5));
 assert(!rd59::allow(ui,game,true,0x0600129d,"imgui","MemAlloc",m,5));
 assert(!rd59::allow(ui,stub,false,0x0600129d,"imgui","MemAlloc",m,5));
 for(unsigned i=0;i<5;i++)assert(!rd59::allow(ui,stub,true,0x0600129d,"imgui","MemAlloc",m,i));
 assert(!rd59::allow(ui,stub,true,0x0600129d,"imgui","MemAlloc",nullptr,5));
}

